# The best design comes before a trade

> Look for the solution that is **as fast as the algorithm and the machine allow**, adapts to each machine by itself, and needs **no compromise**: every player has the same simulation, the quality stays, the code stays clear. What cannot be had together is shown by a proof, not assumed.

## Why

A quick patch cures the case that somebody saw. The others of its kind stay, and the next person builds on the patch. A number that fits one computer is wrong on the next one.

## How

1. Name the **class** of the fault, not the one case.
2. Cure it in the layer that **owns** it, once for all its users.
3. Compare at least two designs by correctness, equal results for every player, speed, and what a reader has to know.
4. **Measure** speed before and after, in the program that players get.
5. What depends on the machine (cores, memory, the size of a piece of work) is **read or measured there**, never written into the code.
6. A trade is left? Show by a test or a source why both cannot be had.
7. Leave nothing "for now". What has to wait gets an issue, and the comment links it.

## Example

| | A script fails in a folder with a space |
|---|---|
| wrong | quotes at the one place that failed |
| right | one function that starts every program, and a test with such a folder |

## Guard

[`ScriptRules.NothingIsLeftForNowWithoutItsIssue`](../../tests/launch/ScriptRules.cpp) reads the build files, workflows, tools and scripts: a comment with a word such as "workaround", "for now", "hack" or "temporary" links its issue.

**The review judges the rest,** as no program can: Is this the owning layer? Is the whole class cured? Which design was turned down, and why? Which number belongs to one machine?

## Exception

None. What is older stands in `kStillThere` of the test, a list that only gets shorter.
