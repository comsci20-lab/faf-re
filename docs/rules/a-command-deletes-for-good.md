# A command deletes for good

> What a command, build or script deletes is **gone, and its space is free**. It never goes to the trash of Windows, macOS or Linux.

## Why

`scfa clean` is there to free the disk. In a trash the files still take their space, and what the user threw away himself is lost among them.

## How

1. Delete with `scfa_delete` ([`ScfaDelete.cmake`](../../cmake/ScfaDelete.cmake)). It also refuses a folder that `scfa` did not make.
2. A test that needs a trash uses one of its own, or takes its file out again.

## Example

| | A cache is cleared |
|---|---|
| wrong | `gio trash "$dir"` |
| right | `scfa_delete(kept "${dir}" "${path}")` |

## Guard

[`ScriptRules.ACommandDeletesForGood`](../../tests/launch/ScriptRules.cpp) reads the build files, workflows, tools and scripts, and refuses the known calls of a trash.

## Exception

**The game itself.** A replay, save or profile that a player deletes goes to the trash, so that he can take it back.
