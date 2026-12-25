# A command says what it does and guesses nothing

> `scfa <do> <how> <what> [--target <system>]`: each word is from a closed list, each question has its place, and **what is not in [the table](../../cmake/settings/parts.cmake) is refused before anything starts**.

## Why

A command that guesses does something else than its reader thinks: one with a misspelled part ran all tests, and `perf` handed the word `release` to the game. A person learns that after minutes, an assistant often never.

## How

1. **One table** has every combination of verb, way, part and system: what runs, or the reason why it does not. Help, refusals and tests read it.
2. **A refusal** names the reason and a line that runs.
3. **One spelling** for each thing. A verb that has one way only takes no word for it: `scfa perf game`.
4. **A flag means the same at each place.** `--target` and its like are taken out of the line before a command sees its words, by [one reader](../../cmake/launch/line.cmake) with [one table](../../cmake/settings/flags.cmake). Any other goes to the game or to ctest, and the first line shows it. One that is nearly ours is refused, with the right one, as is each where neither starts.
5. **A default** exists only where `scfa help` names it. The first line of a run shows the command in full.
6. **No hidden step.** What a command changes outside its build folder, or starts besides, its help says. A choice by what changed needs the word `changed`.
7. **What was asked for and did not run is a failure.** What only another system can do is named: `not here: editor (...)`.

## Example

| | Somebody types `servers` for `server` behind `scfa test dev` |
|---|---|
| wrong | it runs all tests, as ctest passes over the word |
| right | it runs nothing and answers `Write: scfa test dev server` |

## Guard

[`PartRules`](../../tests/launch/PartRules.cpp) looks at every combination of the table, and at every command that a guide shows. [`Programs.AnOptionThatCtestDoesNotTakeStopsBeforeTheBuild`](../../tests/launch/ProgramTests.cpp) does it for the options of ctest.

[`LineRules`](../../tests/launch/LineRules.cpp) puts a flag at each place, and sees what a dry run starts.

## Exception

**What an option of the game or of ctest means** nobody looks up here: the word behind it goes with it, unless it is one of ours. ctest's options that build, send or run something else are refused.
