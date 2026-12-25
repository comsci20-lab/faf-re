# Every program fails early, loudly and never stalls

> A program does what was asked, or it **stops at the first fault, says what is wrong and ends with an error**. Whoever looks sees at once whether it works or stands. This holds for the game, commands, tests, scripts and workflows.

## Why

A silent fallback turns one fault into a wrong result somewhere else, and the search begins at the wrong end. A step that ends green after an error proves nothing. A log that is silent for an hour looks the same for work and for a stall.

## How

1. **Fail fast.** Check input, versions and settings before the work begins.
2. **Fail loud.** The message names what failed, the value found, the value needed and the next step. The exit code is not 0.
3. **No silent fallback.** Another way is taken only when its result is right too, and the log says which one and why. No empty `catch`, no ignored result, no default in place of a missing value.
4. **Observable.** A long step shows [a sign of life](a-program-prints-only-what-one-acts-on.md). Its log is kept when it fails.
5. **Stall-free.** A wait names what it waits for, and ends when that can no longer come. Progress decides, never a time limit: a slow computer is no fault.
6. **Whole or not at all.** After a failure the old state is there, or the next run finishes the work.

## Example

```cmake
# wrong: goes on with an empty version
execute_process(COMMAND clang --version OUTPUT_VARIABLE found)

# right
execute_process(COMMAND clang --version OUTPUT_VARIABLE found COMMAND_ERROR_IS_FATAL ANY)
```

## Guard

[`pr-guards.js`](../../.github/scripts/pr-guards.js) stops a pull request that adds `continue-on-error: true` or `|| true`, until a maintainer accepts it.

[`Programs.AWorkflowTellsAStepThatStandsFromOneThatWorks`](../../tests/launch/ProgramTests.cpp) reads the sign of life of a step that works and of one that stands.

No check looks for the rest yet: the reviewer asks.

## Exception

A match that runs does not end over bad data from outside, such as a packet or a mod: it refuses that data and logs it. In the simulation every machine does so in the same way.
