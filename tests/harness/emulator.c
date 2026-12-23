/*
 * Runs one linked test file against the compiled game.
 *
 * This is a small interpreter for the GBA's Thumb instruction set. It loads
 * pokefirered.elf (your real, compiled source) and a test ELF, then calls each
 * test in turn with freshly cleared RAM. It contains no game logic. The only
 * things it provides are what the console itself would: the CPU, the memory
 * map, and the handful of BIOS calls the game uses.
 *
 * Usage: emulator [options] GAME_ELF TEST_ELF
 *   --name NAME       label printed for this file
 *   --filter TEXT     only run tests whose name contains TEXT
 *   --list            print test names, don't run them
 *   --verbose         print passing tests as well as failing ones
 *   --color           colorize output
 *   --result FILE     write "passed failed" counts to FILE
 *   --coverage FILE   write the game addresses that were executed to FILE
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t s32;

#define ROM_BASE 0x08000000u
#define ROM_SIZE 0x02000000u
/* Memory that exists only for the tests, so they never displace game data. */
#define TEST_ROM_BASE 0x0A000000u
#define TEST_ROM_SIZE 0x00200000u
#define TEST_RAM_BASE 0x0B000000u
#define TEST_RAM_SIZE 0x00100000u
#define TEST_STACK_TOP (TEST_RAM_BASE + TEST_RAM_SIZE - 16)
/* Where tests report to the host. Must match test.c. */
#define REPORT_CHECK 0x0C000000u
#define REPORT_CASE 0x0C000004u
#define ALLOW_NULL_READS 0x0C000008u

#define RETURN_ADDRESS 0x0F000000u
#define MAX_INSTRUCTIONS 100000000ull

struct Region
{
    const char *name;
    u32 base, size;
    int writable;
    u8 *mem;
};

static struct Region sRegions[] = {
    {"EWRAM", 0x02000000, 0x40000, 1, NULL},
    {"IWRAM", 0x03000000, 0x8000, 1, NULL},
    {"IO", 0x04000000, 0x400, 1, NULL},
    {"PALETTE", 0x05000000, 0x400, 1, NULL},
    {"VRAM", 0x06000000, 0x18000, 1, NULL},
    {"OAM", 0x07000000, 0x400, 1, NULL},
    {"ROM", ROM_BASE, ROM_SIZE, 0, NULL},
    {"TEST_ROM", TEST_ROM_BASE, TEST_ROM_SIZE, 0, NULL},
    {"TEST_RAM", TEST_RAM_BASE, TEST_RAM_SIZE, 1, NULL},
};
#define NUM_REGIONS (sizeof(sRegions) / sizeof(sRegions[0]))

struct Symbol { u32 addr, size; const char *name; };

static struct Symbol *sGameFuncs;
static int sNumGameFuncs;
static u8 *sCovered;

static u32 R[16];
static int fN, fZ, fC, fV;
static jmp_buf sTestEnd;
static int sFailed;
static u32 sNumChecks;
static char sFailure[4096];
static char sCase[256];
static int sAllowNullReads;

static int sColor;
#define C(code) (sColor ? "\033[" code "m" : "")

static void Die(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(2);
}

/* ---------- failures ---------- */

static const char *DescribeAddress(u32 addr)
{
    static char buf[256];
    int i;
    addr &= ~1u;
    for (i = 0; i < sNumGameFuncs; i++)
    {
        if (addr >= sGameFuncs[i].addr && addr < sGameFuncs[i].addr + sGameFuncs[i].size)
        {
            snprintf(buf, sizeof(buf), "%s+0x%X", sGameFuncs[i].name, addr - sGameFuncs[i].addr);
            return buf;
        }
    }
    if (addr >= TEST_ROM_BASE && addr < TEST_ROM_BASE + TEST_ROM_SIZE)
        return "the test itself";
    snprintf(buf, sizeof(buf), "0x%08X", addr);
    return buf;
}

static void Crash(const char *fmt, ...)
{
    char msg[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    snprintf(sFailure, sizeof(sFailure), "crashed: %s\n        in %s", msg, DescribeAddress(R[15] - 4));
    sFailed = 1;
    longjmp(sTestEnd, 1);
}

/* ---------- memory ---------- */

static u8 *Lookup(u32 addr, u32 size, int write)
{
    size_t i;
    for (i = 0; i < NUM_REGIONS; i++)
    {
        struct Region *r = &sRegions[i];
        if (addr - r->base < r->size && addr - r->base + size <= r->size)
        {
            if (write && !r->writable)
                Crash("wrote to read-only memory at 0x%08X", addr);
            return r->mem + (addr - r->base);
        }
    }
    Crash("%s invalid address 0x%08X", write ? "wrote to" : "read from", addr);
    return NULL;
}

static u32 Read8(u32 a)
{
    /* A real GBA gives leftovers of the last BIOS instruction instead of crashing. */
    if (sAllowNullReads && a < 16)
        return 0xE3A02004u >> (a & 3) * 8 & 0xFF;
    return *Lookup(a, 1, 0);
}
static u32 Read16(u32 a)
{
    u8 *p;
    if (a & 1)
        Crash("misaligned 16-bit read from 0x%08X", a);
    p = Lookup(a, 2, 0);
    return p[0] | p[1] << 8;
}
static u32 Read32(u32 a)
{
    u8 *p;
    if (a & 3)
        Crash("misaligned 32-bit read from 0x%08X", a);
    p = Lookup(a, 4, 0);
    return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24;
}
static void Write8(u32 a, u32 v) { *Lookup(a, 1, 1) = v; }
static void Write16(u32 a, u32 v)
{
    u8 *p;
    if (a & 1)
        Crash("misaligned 16-bit write to 0x%08X", a);
    /* DMA isn't emulated. Say so instead of silently skipping the copy. */
    if ((a == 0x040000BA || a == 0x040000C6 || a == 0x040000D2 || a == 0x040000DE) && (v & 0x8000))
        Crash("started a DMA transfer, which the test emulator doesn't support");
    p = Lookup(a, 2, 1);
    p[0] = v; p[1] = v >> 8;
}

static void ReadString(char *dst, size_t size, u32 addr)
{
    size_t i;
    for (i = 0; i + 1 < size && (dst[i] = Read8(addr + i)) != 0; i++)
        ;
    dst[i] = 0;
}

/* The struct TestCheck that tests hand over. Must match test.c. */
static void HandleCheck(u32 p)
{
    char file[256], expr[1024];
    const char *base;
    u32 kind, actual, expected;

    sNumChecks++;
    if (Read32(p))
        return;
    ReadString(file, sizeof(file), Read32(p + 4));
    ReadString(expr, sizeof(expr), Read32(p + 12));
    kind = Read32(p + 16);
    actual = Read32(p + 20);
    expected = Read32(p + 24);
    base = strstr(file, "tests/");
    if (base == NULL)
        base = file;
    if (kind)
        snprintf(sFailure, sizeof(sFailure), "%s\n        expected %d (0x%X), got %d (0x%X)\n        at %s:%u",
                 expr, (s32)expected, expected, (s32)actual, actual, base, Read32(p + 8));
    else
        snprintf(sFailure, sizeof(sFailure), "%s\n        at %s:%u", expr, base, Read32(p + 8));
    sFailed = 1;
    longjmp(sTestEnd, 1);
}

static void Write32(u32 a, u32 v)
{
    u8 *p;
    if (a == REPORT_CHECK)
    {
        HandleCheck(v);
        return;
    }
    if (a == REPORT_CASE)
    {
        ReadString(sCase, sizeof(sCase), v);
        return;
    }
    if (a == ALLOW_NULL_READS)
    {
        sAllowNullReads = v;
        return;
    }
    if (a & 3)
        Crash("misaligned 32-bit write to 0x%08X", a);
    if ((a == 0x040000B8 || a == 0x040000C4 || a == 0x040000D0 || a == 0x040000DC) && (v & 0x80000000))
        Crash("started a DMA transfer, which the test emulator doesn't support");
    p = Lookup(a, 4, 1);
    p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24;
}

/* ---------- CPU ---------- */

static u32 SetNZ(u32 v) { fN = v >> 31; fZ = v == 0; return v; }
static u32 AddC(u32 a, u32 b, u32 c)
{
    uint64_t r = (uint64_t)a + b + c;
    fC = r >> 32;
    fV = (~(a ^ b) & (a ^ (u32)r)) >> 31;
    return SetNZ((u32)r);
}
static u32 Sub(u32 a, u32 b) { return AddC(a, ~b, 1); }

static u32 Lsl(u32 v, u32 n)
{
    if (n == 0) return SetNZ(v);
    fC = n <= 32 ? (n == 32 ? v & 1 : (v >> (32 - n)) & 1) : 0;
    return SetNZ(n < 32 ? v << n : 0);
}
static u32 Lsr(u32 v, u32 n)
{
    if (n == 0) return SetNZ(v);
    fC = n <= 32 ? (v >> (n - 1)) & 1 : 0;
    return SetNZ(n < 32 ? v >> n : 0);
}
static u32 Asr(u32 v, u32 n)
{
    if (n == 0) return SetNZ(v);
    if (n >= 32) { fC = v >> 31; return SetNZ(fC ? 0xFFFFFFFF : 0); }
    fC = (v >> (n - 1)) & 1;
    return SetNZ((v >> n) | ((v >> 31) ? ~(0xFFFFFFFFu >> n) : 0));
}
static u32 Ror(u32 v, u32 n)
{
    if (n == 0) return SetNZ(v);
    n &= 31;
    if (n) v = v >> n | v << (32 - n);
    fC = v >> 31;
    return SetNZ(v);
}

static void Branch(u32 addr)
{
    if (!(addr & 1) && addr != RETURN_ADDRESS)
        Crash("jumped to 0x%08X, which isn't Thumb code (bad function pointer?)", addr);
    R[15] = addr & ~1u;
}

static void BiosCall(u32 n)
{
    u32 src = R[0], dst = R[1], ctl = R[2], count, i;
    switch (n)
    {
    case 0x06: /* Div */
        if (R[1] == 0) Crash("divided by zero");
        {
            s32 a = R[0], b = R[1];
            s32 q = b == -1 ? (s32)(0u - (u32)a) : a / b;
            R[0] = q;
            R[1] = (u32)a - (u32)q * (u32)b;
            R[3] = q < 0 ? 0u - (u32)q : (u32)q;
        }
        break;
    case 0x08: /* Sqrt */
        for (i = 0; (uint64_t)(i + 1) * (i + 1) <= src; i++) ;
        R[0] = i;
        break;
    case 0x0B: /* CpuSet */
    case 0x0C: /* CpuFastSet */
        count = ctl & 0x1FFFFF;
        if (n == 0x0C) count = (count + 7) & ~7u;
        if (n == 0x0C || ctl & 0x04000000)
            for (i = 0; i < count; i++) Write32(dst + i * 4, Read32(ctl & 0x01000000 ? src : src + i * 4));
        else
            for (i = 0; i < count; i++) Write16(dst + i * 2, Read16(ctl & 0x01000000 ? src : src + i * 2));
        break;
    default:
        Crash("used BIOS call 0x%02X, which the test emulator doesn't support", n);
    }
}

static int Condition(int c)
{
    int r;
    switch (c >> 1)
    {
    case 0: r = fZ; break;
    case 1: r = fC; break;
    case 2: r = fN; break;
    case 3: r = fV; break;
    case 4: r = fC && !fZ; break;
    case 5: r = fN == fV; break;
    default: r = !fZ && fN == fV; break;
    }
    return c & 1 ? !r : r;
}

static void Step(void)
{
    u32 pc = R[15], op, d, s, imm, a, i;

    if (pc - ROM_BASE < ROM_SIZE)
        sCovered[(pc - ROM_BASE) >> 1] = 1;
    op = Read16(pc);
    R[15] = pc + 4; /* What an instruction sees when it reads pc. */
    d = op & 7;
    s = op >> 3 & 7;
#define NEXT (R[15] = pc + 2)

    switch (op >> 12)
    {
    case 0x0:
    case 0x1:
        imm = op >> 6 & 31;
        switch (op >> 11)
        {
        case 0: R[d] = Lsl(R[s], imm); break;
        case 1: R[d] = Lsr(R[s], imm ? imm : 32); break;
        case 2: R[d] = Asr(R[s], imm ? imm : 32); break;
        case 3:
            a = op & 0x400 ? (op >> 6 & 7) : R[op >> 6 & 7];
            R[d] = op & 0x200 ? Sub(R[s], a) : AddC(R[s], a, 0);
            break;
        }
        NEXT;
        break;
    case 0x2:
    case 0x3:
        d = op >> 8 & 7;
        imm = op & 0xFF;
        switch (op >> 11 & 3)
        {
        case 0: R[d] = SetNZ(imm); break;
        case 1: Sub(R[d], imm); break;
        case 2: R[d] = AddC(R[d], imm, 0); break;
        case 3: R[d] = Sub(R[d], imm); break;
        }
        NEXT;
        break;
    case 0x4:
        if (op & 0x800) /* ldr rd, [pc, #imm] */
        {
            R[op >> 8 & 7] = Read32((R[15] & ~3u) + (op & 0xFF) * 4);
            NEXT;
        }
        else if (op & 0x400) /* high registers, bx */
        {
            d |= op >> 4 & 8;
            s = op >> 3 & 15;
            switch (op >> 8 & 3)
            {
            case 0: a = R[d] + R[s]; if (d == 15) { R[15] = a & ~1u; return; } R[d] = a; break;
            case 1: Sub(R[d], R[s]); break;
            case 2: a = R[s]; if (d == 15) { R[15] = a & ~1u; return; } R[d] = a; break;
            case 3: Branch(R[s]); return;
            }
            NEXT;
        }
        else
        {
            switch (op >> 6 & 15)
            {
            case 0x0: R[d] = SetNZ(R[d] & R[s]); break;
            case 0x1: R[d] = SetNZ(R[d] ^ R[s]); break;
            case 0x2: R[d] = Lsl(R[d], R[s] & 0xFF); break;
            case 0x3: R[d] = Lsr(R[d], R[s] & 0xFF); break;
            case 0x4: R[d] = Asr(R[d], R[s] & 0xFF); break;
            case 0x5: R[d] = AddC(R[d], R[s], fC); break;
            case 0x6: R[d] = AddC(R[d], ~R[s], fC); break;
            case 0x7: R[d] = Ror(R[d], R[s] & 0xFF); break;
            case 0x8: SetNZ(R[d] & R[s]); break;
            case 0x9: R[d] = Sub(0, R[s]); break;
            case 0xA: Sub(R[d], R[s]); break;
            case 0xB: AddC(R[d], R[s], 0); break;
            case 0xC: R[d] = SetNZ(R[d] | R[s]); break;
            case 0xD: R[d] = SetNZ(R[d] * R[s]); break;
            case 0xE: R[d] = SetNZ(R[d] & ~R[s]); break;
            case 0xF: R[d] = SetNZ(~R[s]); break;
            }
            NEXT;
        }
        break;
    case 0x5: /* load/store, register offset */
        a = R[s] + R[op >> 6 & 7];
        switch (op >> 9 & 7)
        {
        case 0: Write32(a, R[d]); break;
        case 1: Write16(a, R[d]); break;
        case 2: Write8(a, R[d]); break;
        case 3: R[d] = (u32)(s32)(int8_t)Read8(a); break;
        case 4: R[d] = Read32(a); break;
        case 5: R[d] = Read16(a); break;
        case 6: R[d] = Read8(a); break;
        case 7: R[d] = (u32)(s32)(int16_t)Read16(a); break;
        }
        NEXT;
        break;
    case 0x6:
        a = R[s] + (op >> 6 & 31) * 4;
        if (op & 0x800) R[d] = Read32(a); else Write32(a, R[d]);
        NEXT;
        break;
    case 0x7:
        a = R[s] + (op >> 6 & 31);
        if (op & 0x800) R[d] = Read8(a); else Write8(a, R[d]);
        NEXT;
        break;
    case 0x8:
        a = R[s] + (op >> 6 & 31) * 2;
        if (op & 0x800) R[d] = Read16(a); else Write16(a, R[d]);
        NEXT;
        break;
    case 0x9:
        a = R[13] + (op & 0xFF) * 4;
        if (op & 0x800) R[op >> 8 & 7] = Read32(a); else Write32(a, R[op >> 8 & 7]);
        NEXT;
        break;
    case 0xA:
        R[op >> 8 & 7] = (op & 0x800 ? R[13] : R[15] & ~3u) + (op & 0xFF) * 4;
        NEXT;
        break;
    case 0xB:
        if ((op & 0xF00) == 0) /* add sp, #imm */
        {
            imm = (op & 0x7F) * 4;
            R[13] += op & 0x80 ? 0u - imm : imm;
        }
        else if ((op & 0xE00) == 0x400) /* push */
        {
            for (i = 0, a = 0; i < 9; i++) a += op >> i & 1;
            a = R[13] -= a * 4;
            for (i = 0; i < 8; i++) if (op >> i & 1) { Write32(a, R[i]); a += 4; }
            if (op & 0x100) Write32(a, R[14]);
        }
        else if ((op & 0xE00) == 0xC00) /* pop */
        {
            a = R[13];
            for (i = 0; i < 8; i++) if (op >> i & 1) { R[i] = Read32(a); a += 4; }
            if (op & 0x100)
            {
                R[13] = a + 4;
                R[15] = Read32(a) & ~1u;
                return;
            }
            R[13] = a;
        }
        else
            Crash("undefined instruction 0x%04X", op);
        NEXT;
        break;
    case 0xC: /* ldmia/stmia */
        d = op >> 8 & 7;
        a = R[d];
        for (i = 0; i < 8; i++)
        {
            if (!(op >> i & 1)) continue;
            if (op & 0x800) R[i] = Read32(a); else Write32(a, R[i]);
            a += 4;
        }
        if (!(op & 0x800) || !(op >> d & 1))
            R[d] = a;
        NEXT;
        break;
    case 0xD:
        i = op >> 8 & 15;
        if (i == 15)
        {
            BiosCall(op & 0xFF);
            NEXT;
        }
        else if (i == 14)
            Crash("undefined instruction 0x%04X", op);
        else if (Condition(i))
            R[15] += (u32)(s32)(int8_t)(op & 0xFF) * 2;
        else
            NEXT;
        break;
    case 0xE:
        if (op & 0x800)
            Crash("undefined instruction 0x%04X", op);
        R[15] += ((op & 0x7FF) ^ 0x400) * 2 - 0x800;
        break;
    case 0xF:
        if (!(op & 0x800))
        {
            R[14] = R[15] + ((((op & 0x7FF) ^ 0x400) - 0x400) << 12);
            NEXT;
        }
        else
        {
            a = R[14] + (op & 0x7FF) * 2;
            R[14] = (pc + 2) | 1;
            R[15] = a & ~1u;
        }
        break;
    }
}

static void RunTest(u32 func)
{
    uint64_t n;
    size_t i;

    for (i = 0; i < NUM_REGIONS; i++)
        if (sRegions[i].writable)
            memset(sRegions[i].mem, 0, sRegions[i].size);
    memset(R, 0, sizeof(R));
    fN = fZ = fC = fV = 0;
    sFailed = 0;
    sNumChecks = 0;
    sCase[0] = 0;
    sAllowNullReads = 0;
    if (setjmp(sTestEnd))
        return;
    R[13] = TEST_STACK_TOP;
    R[14] = RETURN_ADDRESS;
    Branch(func | 1);
    for (n = 0; R[15] != RETURN_ADDRESS; n++)
    {
        if (n > MAX_INSTRUCTIONS)
        {
            R[15] += 4;
            Crash("ran for too long (infinite loop?)");
        }
        Step();
    }
    if (sNumChecks == 0)
    {
        strcpy(sFailure, "the test finished without checking anything");
        sFailed = 1;
    }
}

/* ---------- ELF loading ---------- */

static u8 *ReadFile(const char *path, long *size)
{
    FILE *f = fopen(path, "rb");
    u8 *data;
    if (f == NULL) Die("can't open %s", path);
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    rewind(f);
    data = malloc(*size);
    if (data == NULL || fread(data, 1, *size, f) != (size_t)*size) Die("can't read %s", path);
    fclose(f);
    return data;
}

static u32 E16(const u8 *p) { return p[0] | p[1] << 8; }
static u32 E32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }

/* Loads read-only segments, and calls visit() for each symbol. */
static void LoadElf(const char *path, void (*visit)(const char *name, u32 value, u32 size, int type))
{
    long size;
    u8 *elf = ReadFile(path, &size);
    u32 i, j;
    size_t k;

    if (size < 52 || memcmp(elf, "\177ELF\1\1", 6) != 0) Die("%s isn't a 32-bit ELF file", path);
    for (i = 0; i < E16(elf + 44); i++)
    {
        u8 *ph = elf + E32(elf + 28) + i * E16(elf + 42);
        u32 addr = E32(ph + 12), filesz = E32(ph + 16);
        if (E32(ph) != 1 || filesz == 0) continue;
        for (k = 0; k < NUM_REGIONS; k++)
        {
            struct Region *r = &sRegions[k];
            if (r->writable || addr - r->base >= r->size) continue;
            if (addr - r->base + filesz > r->size) Die("%s is too big", path);
            memcpy(r->mem + (addr - r->base), elf + E32(ph + 4), filesz);
        }
    }
    for (i = 0; i < E16(elf + 48); i++)
    {
        u8 *sh = elf + E32(elf + 32) + i * E16(elf + 46);
        u8 *strs;
        if (E32(sh + 4) != 2) continue;
        strs = elf + E32(elf + E32(elf + 32) + E32(sh + 24) * E16(elf + 46) + 16);
        for (j = 0; j < E32(sh + 20) / 16; j++)
        {
            u8 *sym = elf + E32(sh + 16) + j * 16;
            visit((char *)strs + E32(sym), E32(sym + 4), E32(sym + 8), sym[12] & 15);
        }
    }
    /* elf stays allocated because symbol names point into it. */
}

static void VisitGameSymbol(const char *name, u32 value, u32 size, int type)
{
    static int cap;
    if (type != 2 || size == 0) return;
    if (sNumGameFuncs == cap)
    {
        cap = cap ? cap * 2 : 16384;
        sGameFuncs = realloc(sGameFuncs, cap * sizeof(*sGameFuncs));
        if (sGameFuncs == NULL) Die("out of memory");
    }
    sGameFuncs[sNumGameFuncs].addr = value & ~1u;
    sGameFuncs[sNumGameFuncs].size = size;
    sGameFuncs[sNumGameFuncs++].name = name;
}

static u32 sTestsStart, sTestsEnd;
static void VisitTestSymbol(const char *name, u32 value, u32 size, int type)
{
    (void)size; (void)type;
    if (strcmp(name, "gTestsStart") == 0) sTestsStart = value;
    if (strcmp(name, "gTestsEnd") == 0) sTestsEnd = value;
}

int main(int argc, char **argv)
{
    /* Static so that their values survive the longjmp out of a failing test. */
    static const char *filter, *result, *coverage, *label;
    static int list, verbose, passed, failed, i;
    static char out[1 << 20];
    static size_t len, k;
    static u32 t;
    static FILE *f;

    for (i = 1; i < argc && argv[i][0] == '-'; i++)
    {
        if (!strcmp(argv[i], "--list")) list = 1;
        else if (!strcmp(argv[i], "--verbose")) verbose = 1;
        else if (!strcmp(argv[i], "--color")) sColor = 1;
        else if (i + 1 >= argc) Die("missing value for %s", argv[i]);
        else if (!strcmp(argv[i], "--filter")) filter = argv[++i];
        else if (!strcmp(argv[i], "--result")) result = argv[++i];
        else if (!strcmp(argv[i], "--coverage")) coverage = argv[++i];
        else if (!strcmp(argv[i], "--name")) label = argv[++i];
        else Die("unknown option %s", argv[i]);
    }
    if (argc - i != 2) Die("usage: emulator [options] GAME_ELF TEST_ELF");
    if (label == NULL) label = argv[i + 1];

    for (k = 0; k < NUM_REGIONS; k++)
        if ((sRegions[k].mem = calloc(1, sRegions[k].size)) == NULL) Die("out of memory");
    if ((sCovered = calloc(1, ROM_SIZE / 2)) == NULL) Die("out of memory");
    LoadElf(argv[i], VisitGameSymbol);
    LoadElf(argv[i + 1], VisitTestSymbol);
    if (setjmp(sTestEnd)) Die("%s: malformed test table", label);

    for (t = sTestsStart; t < sTestsEnd; t += 8)
    {
        char name[512];
        ReadString(name, sizeof(name), Read32(t));
        if (filter && !strstr(name, filter)) continue;
        if (list)
        {
            printf("  %s\n", name);
            continue;
        }
        RunTest(Read32(t + 4));
        if (sFailed)
        {
            failed++;
            len += snprintf(out + len, sizeof(out) - len, "    %sFAIL%s %s\n", C("1;31"), C("0"), name);
            if (sCase[0])
                len += snprintf(out + len, sizeof(out) - len, "        %scase: %s%s\n", C("33"), sCase, C("0"));
            len += snprintf(out + len, sizeof(out) - len, "        %s%s%s\n", C("31"), sFailure, C("0"));
        }
        else
        {
            passed++;
            if (verbose)
                len += snprintf(out + len, sizeof(out) - len, "    %sok%s   %s\n", C("32"), C("0"), name);
        }
        if (len > sizeof(out) - 16384) Die("too much output");
        if (setjmp(sTestEnd)) Die("%s: malformed test table", label);
    }
    if (list) return 0;

    if (passed + failed > 0)
        printf("%s%s%s %s %s(%d/%d)%s\n%s", failed ? C("1;31") : C("1;32"), failed ? "FAIL" : "PASS", C("0"),
               label, C("2"), passed, passed + failed, C("0"), out);
    if (result)
    {
        if ((f = fopen(result, "w")) == NULL) Die("can't write %s", result);
        fprintf(f, "%d %d\n", passed, failed);
        fclose(f);
    }
    if (coverage)
    {
        if ((f = fopen(coverage, "w")) == NULL) Die("can't write %s", coverage);
        for (t = 0; t < ROM_SIZE / 2; t++)
            if (sCovered[t]) fprintf(f, "%08x\n", ROM_BASE + t * 2);
        fclose(f);
    }
    return failed != 0;
}
