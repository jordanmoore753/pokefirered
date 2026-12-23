#ifndef GUARD_TEST_H
#define GUARD_TEST_H

/*
 * Everything a test file needs. Test files are compiled with the game's own
 * compiler and headers, and linked against the compiled game, so they can use
 * any function, variable or constant in it. That includes static ones: just
 * declare them, for example
 *
 *     bool8 ShouldSwitch(void);
 */

#include "global.h"
#include "battle.h"
#include "battle_ai_script_commands.h"
#include "battle_anim.h"
#include "battle_controllers.h"
#include "item.h"
#include "pokemon.h"
#include "random.h"
#include "util.h"
#include "constants/abilities.h"
#include "constants/battle_ai.h"
#include "constants/battle_move_effects.h"
#include "constants/hold_effects.h"
#include "constants/item_effects.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/species.h"

/* ---------- defining tests ---------- */

struct Test
{
    const char *name;
    void (*func)(void);
};

/* TEST("what should happen") { ... }   RAM is cleared before every test. */
#define TEST(name) TEST_(name, __LINE__)
#define TEST_(name, line) TEST__(name, line)
#define TEST__(name, line)                                                  \
    static void Test##line(void);                                           \
    const struct Test gTest##line __attribute__((section(".tests"))) =      \
        {name, Test##line};                                                 \
    static void Test##line(void)

/* ---------- checking results. The first failure ends the test ---------- */

#define ASSERT(cond) TestCheck((cond) != 0, __FILE__, __LINE__, #cond, FALSE, 0, 0)
#define ASSERT_EQ(actual, expected) \
    TestCheckEq((u32)(actual), (u32)(expected), __FILE__, __LINE__, #actual " == " #expected)

/* Labels the current step of a loop, so that a failure says where it was. */
#define CASE(label) TestCase(label)

/*
 * Reading through a NULL pointer fails a test, although a real GBA reads garbage
 * and carries on. Use this around game code that is known to do it. Only affects
 * single byte reads, and is off again in the next test.
 */
void AllowNullReads(bool32 allow);

bool32 MemoryIsEqual(const void *a, const void *b, u32 size);

void TestCheck(bool32 passed, const char *file, u32 line, const char *expr, bool32 hasValues, u32 actual, u32 expected);
void TestCheckEq(u32 actual, u32 expected, const char *file, u32 line, const char *expr);
void TestCase(const char *label);

/* ---------- setting up battles ---------- */

/*
 * Battler ids in the battles set up below. The AI controls the opponents.
 * gActiveBattler and gBattlerAttacker start as OPPONENT, gBattlerTarget as PLAYER.
 */
#define PLAYER 0
#define OPPONENT 1
#define PLAYER_2 2
#define OPPONENT_2 3

/*
 * Trainer battles made with the game's own functions. Every Pokemon sent out
 * is a level 50 Snorlax (player) or Persian (opponent) that knows only Tackle:
 * all Normal type, with no ability that matters to the AI. The rest of both
 * parties is empty.
 */
void SetUpSingleBattle(void);
void SetUpDoubleBattle(void);

/* These set a party slot. If that Pokemon is on the field, so is the change. */
void SetPlayerMon(u8 slot, u16 species, u8 level, u16 move1, u16 move2, u16 move3, u16 move4);
void SetOpponentMon(u8 slot, u16 species, u8 level, u16 move1, u16 move2, u16 move3, u16 move4);
/* As above, with the species' second ability instead of its first. */
void SetOpponentMonAbility2(u8 slot, u16 species, u8 level, u16 move1, u16 move2, u16 move3, u16 move4);

void SetPartyHp(struct Pokemon *mon, u16 hp);
void SetPartyStatus(struct Pokemon *mon, u32 status);
void MakeEgg(struct Pokemon *mon);

/* ---------- controlling the random number generator ---------- */

/*
 * Picks a seed so that the next calls to the game's Random() satisfy
 * Random() % mod == value, in order.
 */
void SeedRandom1(u16 mod1, u16 value1);
void SeedRandom2(u16 mod1, u16 value1, u16 mod2, u16 value2);
void SeedRandom3(u16 mod1, u16 value1, u16 mod2, u16 value2, u16 mod3, u16 value3);

/* Checks how many times Random() was called since the last SeedRandom. */
#define ASSERT_RANDOM_CALLS(count) ASSERT_EQ(CountRandomCalls(), count)
u32 CountRandomCalls(void);

/* ---------- checking the action the AI chose ---------- */

/* What the AI sent to the battle engine. NO_ACTION if it sent nothing. */
#define NO_ACTION 0xEE
u8 ChosenAction(void);
u16 ChosenActionParam(void);

/* The party slot the AI wants to switch to. PARTY_SIZE means "pick one for me". */
#define AI_SWITCH_TARGET (gBattleStruct->AI_monToSwitchIntoId[GetBattlerPosition(gActiveBattler) >> 1])

#define ASSERT_SWITCHES_TO(slot)                     \
{                                                    \
    ASSERT_EQ(ChosenAction(), B_ACTION_SWITCH);      \
    ASSERT_EQ(AI_SWITCH_TARGET, slot);               \
}
#define ASSERT_NO_ACTION() ASSERT_EQ(ChosenAction(), NO_ACTION)

/* ---------- running AI script commands ---------- */

extern const u8 *sAIScriptPtr;
extern void (*const sBattleAICmdTable[])(void);
extern const u8 gJumpTarget[];

#define AI_THINKING_STRUCT (gBattleResources->ai)
#define BATTLE_HISTORY (gBattleResources->battleHistory)

/*
 * Build a command one argument at a time, then run it:
 *
 *     Script(0x05); Byte(AI_USER); Byte(50); Pointer(gJumpTarget);
 *     RUN(Cmd_if_hp_less_than);
 *     ASSERT_JUMPED();
 *
 * RUN also checks that the opcode in Script() belongs to that function.
 */
void Script(u8 opcode);
void Byte(u32 value);
void Hword(u32 value);
void Word(u32 value);
void Pointer(const void *value);

#define RUN(func)                                                                       \
{                                                                                       \
    extern const u8 AddressOf_##func[];                                                 \
    TestCheck(CommandIs(AddressOf_##func), __FILE__, __LINE__,                          \
              "the opcode belongs to " #func, FALSE, 0, 0);                             \
    RunCommand();                                                                       \
}
bool32 CommandIs(const u8 *func);
void RunCommand(void);

/* The script went to gJumpTarget, or carried on with the next command. */
#define ASSERT_JUMPED() ASSERT(sAIScriptPtr == gJumpTarget)
#define ASSERT_CONTINUED() ASSERT(sAIScriptPtr == ScriptEnd())
/* The command left the script pointer where it was. */
#define ASSERT_STAYED() ASSERT(sAIScriptPtr == ScriptStart())
const u8 *ScriptStart(void);
const u8 *ScriptEnd(void);

#define RESULT (AI_THINKING_STRUCT->funcResult)

#endif // GUARD_TEST_H
