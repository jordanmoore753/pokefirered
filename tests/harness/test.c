#include "test.h"
#include "battle_gfx_sfx_util.h"
#include "load_save.h"
#include "malloc.h"

/* ---------- reporting to emulator.c ---------- */

#define REPORT_CHECK (*(volatile u32 *)0x0C000000)
#define REPORT_CASE (*(volatile u32 *)0x0C000004)
#define ALLOW_NULL_READS (*(volatile u32 *)0x0C000008)

struct TestCheck
{
    bool32 passed;
    const char *file;
    u32 line;
    const char *expr;
    bool32 hasValues;
    u32 actual;
    u32 expected;
};

void TestCheck(bool32 passed, const char *file, u32 line, const char *expr, bool32 hasValues, u32 actual, u32 expected)
{
    struct TestCheck check;

    check.passed = passed;
    check.file = file;
    check.line = line;
    check.expr = expr;
    check.hasValues = hasValues;
    check.actual = actual;
    check.expected = expected;
    REPORT_CHECK = (u32)&check;
}

void TestCheckEq(u32 actual, u32 expected, const char *file, u32 line, const char *expr)
{
    TestCheck(actual == expected, file, line, expr, TRUE, actual, expected);
}

void TestCase(const char *label)
{
    REPORT_CASE = (u32)label;
}

void AllowNullReads(bool32 allow)
{
    ALLOW_NULL_READS = allow;
}

/* The game doesn't include memcmp. */
bool32 MemoryIsEqual(const void *a, const void *b, u32 size)
{
    const u8 *bytesA = a, *bytesB = b;
    u32 i;

    for (i = 0; i < size; i++)
        if (bytesA[i] != bytesB[i])
            return FALSE;
    return TRUE;
}

/* ---------- battles ---------- */

/* Static in pokemon.c. Fills gBattleMons from a slot of the player's party. */
void CopyPlayerPartyMonToBattleData(u8 battlerId, u8 partyIndex);

static void CopyToField(u8 battler, struct Pokemon *mon)
{
    struct Pokemon saved = gPlayerParty[0];

    if (mon != &gPlayerParty[0])
        gPlayerParty[0] = *mon;
    CopyPlayerPartyMonToBattleData(battler, 0);
    gPlayerParty[0] = saved;
}

static void SetMon(struct Pokemon *party, u8 side, u8 slot, u16 species, u8 level, u8 abilityNum, const u16 *moves)
{
    struct Pokemon *mon = &party[slot];
    u8 i;

    CreateMon(mon, species, level, 0, TRUE, 0, OT_ID_PRESET, 0);
    SetMonData(mon, MON_DATA_ABILITY_NUM, &abilityNum);
    for (i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(mon, moves[i], i);
    for (i = side; i < gBattlersCount; i += 2)
        if (gBattlerPartyIndexes[i] == slot)
            CopyToField(i, mon);
}

#define MOVES(moves) moves[0] = move1; moves[1] = move2; moves[2] = move3; moves[3] = move4

void SetPlayerMon(u8 slot, u16 species, u8 level, u16 move1, u16 move2, u16 move3, u16 move4)
{
    u16 moves[MAX_MON_MOVES];

    MOVES(moves);
    SetMon(gPlayerParty, B_SIDE_PLAYER, slot, species, level, 0, moves);
}

void SetOpponentMon(u8 slot, u16 species, u8 level, u16 move1, u16 move2, u16 move3, u16 move4)
{
    u16 moves[MAX_MON_MOVES];

    MOVES(moves);
    SetMon(gEnemyParty, B_SIDE_OPPONENT, slot, species, level, 0, moves);
}

void SetOpponentMonAbility2(u8 slot, u16 species, u8 level, u16 move1, u16 move2, u16 move3, u16 move4)
{
    u16 moves[MAX_MON_MOVES];

    MOVES(moves);
    SetMon(gEnemyParty, B_SIDE_OPPONENT, slot, species, level, 1, moves);
}

static void SetUpBattle(u32 typeFlags, u8 battlersCount)
{
    u8 i;

    /* So that nothing is left if a test sets up several battles. The tests' own
       variables and the stack are elsewhere, see emulator.c. */
    memset((void *)EWRAM_START, 0, EWRAM_END - EWRAM_START);
    memset((void *)IWRAM_START, 0, IWRAM_END - IWRAM_START);

    InitHeap(gHeap, HEAP_SIZE);
    SetSaveBlocksPointers();
    gBattleTypeFlags = typeFlags;
    AllocateBattleResources();
    AllocateBattleSpritesData();
    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();

    gBattlersCount = battlersCount;
    for (i = 0; i < battlersCount; i++)
    {
        gBattlerPositions[i] = i;
        gBattlerPartyIndexes[i] = i / 2;
        gLastHitBy[i] = 0xFF;
        gBattleStruct->monToSwitchIntoId[i] = PARTY_SIZE;
    }
    gBattleStruct->AI_monToSwitchIntoId[0] = PARTY_SIZE;
    gBattleStruct->AI_monToSwitchIntoId[1] = PARTY_SIZE;

    for (i = 0; i < battlersCount / 2; i++)
    {
        SetPlayerMon(i, SPECIES_SNORLAX, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
        SetOpponentMon(i, SPECIES_PERSIAN, 50, MOVE_TACKLE, MOVE_NONE, MOVE_NONE, MOVE_NONE);
    }

    gActiveBattler = OPPONENT;
    gBattlerAttacker = OPPONENT;
    gBattlerTarget = PLAYER;
    for (i = 0; i < MAX_BATTLERS_COUNT; i++)
        gBattleBufferB[i][0] = NO_ACTION;
    SeedRandom1(1, 0);
}

void SetUpSingleBattle(void)
{
    SetUpBattle(BATTLE_TYPE_TRAINER, 2);
}

void SetUpDoubleBattle(void)
{
    SetUpBattle(BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE, 4);
}

void SetPartyHp(struct Pokemon *mon, u16 hp)
{
    SetMonData(mon, MON_DATA_HP, &hp);
}

void SetPartyStatus(struct Pokemon *mon, u32 status)
{
    SetMonData(mon, MON_DATA_STATUS, &status);
}

void MakeEgg(struct Pokemon *mon)
{
    bool8 isEgg = TRUE;

    SetMonData(mon, MON_DATA_IS_EGG, &isEgg);
}

/* ---------- random numbers ---------- */

static EWRAM_DATA u32 sSeed = 0;

void SeedRandom3(u16 mod1, u16 value1, u16 mod2, u16 value2, u16 mod3, u16 value3)
{
    /* Trying seeds against the real Random() keeps this right if it changes. */
    for (sSeed = 1; sSeed < 500000; sSeed++)
    {
        gRngValue = sSeed;
        if (Random() % mod1 == value1 && Random() % mod2 == value2 && Random() % mod3 == value3)
        {
            gRngValue = sSeed;
            return;
        }
    }
    TestCheck(FALSE, __FILE__, __LINE__, "found a random seed that gives the requested values", FALSE, 0, 0);
}

void SeedRandom2(u16 mod1, u16 value1, u16 mod2, u16 value2)
{
    SeedRandom3(mod1, value1, mod2, value2, 1, 0);
}

void SeedRandom1(u16 mod1, u16 value1)
{
    SeedRandom3(mod1, value1, 1, 0, 1, 0);
}

u32 CountRandomCalls(void)
{
    u32 end = gRngValue;
    u32 count;

    gRngValue = sSeed;
    for (count = 0; count < 1000 && gRngValue != end; count++)
        Random();
    gRngValue = end;
    return count;
}

/* ---------- the chosen action ---------- */

u8 ChosenAction(void)
{
    if (gBattleBufferB[gActiveBattler][0] != CONTROLLER_TWORETURNVALUES)
        return NO_ACTION;
    return gBattleBufferB[gActiveBattler][1];
}

u16 ChosenActionParam(void)
{
    return gBattleBufferB[gActiveBattler][2] | (gBattleBufferB[gActiveBattler][3] << 8);
}

/* ---------- AI script commands ---------- */

const u8 gJumpTarget[] = {0x5A};

static EWRAM_DATA ALIGNED(4) u8 sScript[64] = {0};
static EWRAM_DATA u32 sScriptLength = 0;

void Script(u8 opcode)
{
    sScriptLength = 0;
    Byte(opcode);
}

void Byte(u32 value)
{
    sScript[sScriptLength++] = value;
}

void Hword(u32 value)
{
    Byte(value);
    Byte(value >> 8);
}

void Word(u32 value)
{
    Hword(value);
    Hword(value >> 16);
}

void Pointer(const void *value)
{
    Word((u32)value);
}

bool32 CommandIs(const u8 *func)
{
    return (const u8 *)sBattleAICmdTable[sScript[0]] == func;
}

void RunCommand(void)
{
    sAIScriptPtr = sScript;
    sBattleAICmdTable[sScript[0]]();
}

const u8 *ScriptStart(void)
{
    return sScript;
}

const u8 *ScriptEnd(void)
{
    return sScript + sScriptLength;
}
