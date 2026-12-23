# TASK

I need to make upgrades to the existing battle system in Pokemon FireRed. To do this, I need to prevent regression.

Write me a regression test suite that tests all of the current behavior of the battle AI switch functionality. Here are your AC:

1. Do not stub/mock files. I need to be able to update the real source files and see if anything broke or not.
2. Colorize the output.
3. Make a test runner that can run all of the tests or a single one.
4. Write a separate test file for each function unless it is a part of another function. In that case, bundle the functions together in one test file.
5. Put the tests into their own directory.

The files to make tests for are:
1. src/battle_ai_switch_items.c
2. src/battle_ai_script_commands.c

If you find functions in these files that are called but aren't covered by our tests, write them, too.
