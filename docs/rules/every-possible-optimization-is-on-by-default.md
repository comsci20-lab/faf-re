# Every possible optimization is on by default

> What makes the game or its build faster is **on**, on every system. One that does without has its reason in the row.

## Why

Only the Windows x64 game was released with a profile and ThinLTO, and nothing said so ([#869](https://github.com/Draiget/scfa-re/issues/869)).

## How

1. Add the option to [`fast.cmake`](../../cmake/settings/fast.cmake).
2. Demand it for players in [`released.cmake`](../../cmake/settings/released.cmake).
3. Show in the pull request what it gains.

## Example

```cmake
# wrong: only for those who know of it
option(SCFA_THINLTO "Faster code" OFF)

# right
scfa_released(PROFILE "optimized for what recorded games ran"
  WINDOWS yes
  WINDOWS+X86 "-- none is recorded")
```

## Guard

- [`ScfaCheckSettings.cmake`](../../cmake/ScfaCheckSettings.cmake) stops a game for players that lacks one.
- [`OptimizeRules.NothingThatMakesTheGameFastIsLeftOut`](../../tests/launch/OptimizeRules.cpp) guards the way there.

## Exception

A measurement without a gain. A fault is no exception: [every gain stays and the cause is cured](every-gain-stays-and-the-cause-is-cured.md), and a gain is not paid with clarity or right results: [the best design comes before a trade](the-best-design-comes-before-a-trade.md). One that could change results is [never on](no-compiler-option-may-change-simulation-results.md).
