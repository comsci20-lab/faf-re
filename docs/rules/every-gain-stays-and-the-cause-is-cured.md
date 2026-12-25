# Every gain stays and the cause is cured

> When something that makes the project better brings a fault, **both** stay: the gain and the right result. The cause is found and cured.

A gain is an optimization, an option, a strict warning, a check, a linter, a cache, a system, a feature.

## Why

Switching the gain off hides the fault. The code stays wrong, the next compiler shows it again, and everybody pays for what is off.

## How

1. **Prove it:** two runs that differ in this one thing, one right and one wrong. Until then call it a suspicion.
2. **Narrow it down:** system, option, file, function. In a build: compile each object both ways, link half of them each way, play a [recorded game](../development/PR_REPLAY_CHECK.md), and halve again until one object is left.
3. **Change our code** so that it is right with everything on. Look for the same fault everywhere else.
4. **Guard it** with a test that [fails without the cure](a-test-is-seen-failing-before-it-counts.md).
5. **Only while no cure is known:** switch off the smallest part, a function before a file, a file before a system. Beside it stand the proven cause, the issue, and what brings the gain back.

## Example

With ThinLTO, which optimizes across all files, the 32-bit game went out of step under Wine on a Mac.

| | |
|---|---|
| wrong | leave ThinLTO off for this game |
| found | `fa::atan2f` was built into `CalculateFiringPitch`. A value stayed in an SSE register while x87 computed, and Rosetta then [calculated with a wrong one](../development/RETAIL_REPLAY_PARITY.md#where-divergences-came-from) |
| right | the x87 blocks name these registers as overwritten ([`SCFA_X87`](../../src/legacy/math/X87Block.h)), and ThinLTO stays on |

## Guard

[`OptimizeRules.AGainLeftOutForAFaultHasItsIssue`](../../tests/launch/OptimizeRules.cpp): each reason in [`fast.cmake`](../../cmake/settings/fast.cmake) and [`released.cmake`](../../cmake/settings/released.cmake) is one of those that are no fault, as "not recorded yet", or links its issue.

## Exception

What the compiler or the system does not have. The row says so and links its documentation.
