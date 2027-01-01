# Battle AI regression tests

These tests record how the battle AI behaves today, so that you can change it
and see what else changed. They call the real functions in your compiled source.
Nothing is stubbed or mocked.

```sh
tests/run_tests.sh                         # everything
tests/run_tests.sh ShouldSwitch            # one function
tests/run_tests.sh ShouldSwitch "Magnet"   # one test, by part of its name
tests/run_tests.sh battle_ai_switch_items  # one folder
tests/run_tests.sh --list                  # what is there
tests/run_tests.sh --coverage              # how much of each function was executed
```

The runner calls `make` itself. It needs the same setup as building the game
(devkitARM and agbcc, see `INSTALL.md`) and a C compiler.

## Layout

| Folder | Contents |
| --- | --- |
| `battle_ai_switch_items/` | Functions in `src/battle_ai_switch_items.c` |
| `battle_ai_script_commands/` | Functions in `src/battle_ai_script_commands.c` |
| `battle_controller_opponent/` | `OpponentHandleChooseMove` and `OpponentHandleChoosePokemon`, which turn the choice of a move or Pokemon into an action |
| `called_functions/` | Functions elsewhere in the game that those two files call |
| `harness/` | What makes the tests run |

There is one test file per function. A helper that is only used by one other
function is tested in that function's file.

## When a test fails

It means that behavior changed, which may be what you wanted. If so, update the
test. Tests whose names start with "known bug" describe mistakes in the original
game. They are there so that you notice if you fix or change one of them.

The tests expect the default build, without `BUGFIX`.

## Adding a test

Create `tests/<folder>/test_<Function>.c`. The runner finds it by itself.

```c
#include "test.h"

bool8 AreStatsRaised(void); /* static functions only need a declaration */

TEST("needs more than three stages in total")
{
    SetUpSingleBattle();
    gBattleMons[OPPONENT].statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 4;
    ASSERT_EQ(AreStatsRaised(), TRUE);
}
```

`harness/test.h` describes everything that is available, such as setting up
parties, choosing what the random number generator returns, and running AI
script commands.

## How it works

The code only runs on a GBA: AI scripts contain 32-bit pointers, for example.
So the runner links each test file against `pokefirered.elf` and executes it with
a small interpreter for the GBA's processor, `harness/emulator.c`. Every test
starts with empty memory. The interpreter doesn't support DMA, interrupts or
graphics. A test that needs those fails with a message that says so.
