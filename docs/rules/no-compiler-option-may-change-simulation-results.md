# No compiler option may change simulation results

> Every computer in a game computes the same simulation, **bit for bit**. No option may change that, however fast it is.

## Why

One player whose build rounds one sum differently is a desync for all: [Sim parity](../../CONTRIBUTING.md#sim-parity-the-rule-that-decides-most-reviews). A lost option passed every check that plays no game on that system ([#870](https://github.com/Draiget/scfa-re/issues/870)).

## How

- What keeps results equal: a row in [`exact.cmake`](../../cmake/settings/exact.cmake).
- What no build may have: a row in [`never.cmake`](../../cmake/settings/never.cmake).
- An option about floating point or the processor that has no row stops the build, also one that is new to clang.
- ThinLTO in a game for people: only when recorded games were played with that system and processor, every checksum equal. `scfa_played` in [`released.cmake`](../../cmake/settings/released.cmake) names them. Windows x86 went out of step while four others were right.
- Not played yet: `GAP (<page>)`. The game builds, its package is called `unproved`, and no release publishes it.
- Never the number of a game that was not played, also not in a trial: it reads as a proof, and no check can tell. The page behind it shows the results, with an altered recording that failed.
- What fits one processor: its row in [`processors.cmake`](../../cmake/settings/processors.cmake), nowhere else.

## Example

| | Option | Effect |
|---|---|---|
| wrong | `-ffast-math` | the compiler may compute other bits |
| wrong | `-ffp-contract=fast` | a product and a sum round once, not twice |
| right | `-ffp-model=precise` | each operation is rounded as it is written |

## Guard

[`ScfaCheckSettings.cmake`](../../cmake/ScfaCheckSettings.cmake) stops each build that lacks a row of the first file or has one of the second, and plants both faults at every run. In [`OptimizeRules`](../../tests/launch/OptimizeRules.cpp), `NoSourceChangesHowNumbersAreRounded` finds a pragma that overrules them, and `EachReleasedPairWasPlayed` is red at a gap.

## Exception

Only in a pull request of its own, with [recorded games](../development/PR_REPLAY_CHECK.md) on every system that the row names.
