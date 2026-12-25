# Every command serves every system or says why

> A command of `scfa` works on macOS, Linux and Windows. Where it cannot, [the table](../development/COMMANDS.md#on-each-system) says `no: <reason>`, with a link that shows it. The same holds for each way to build and for each thing that the shared cache keeps.

## Why

Each system had its own setup and commands ([#610](https://github.com/Draiget/scfa-re/issues/610)). A gap without a reason looks like one that was forgotten. A reason that nobody can look up hides one: the interface pictures were drawn anew in every build folder on Windows, because the table said that Chrome does not tell its version there. Its file does.

## How

1. Write the command once, in [`cmake/launch/commands`](../../cmake/launch/commands).
2. Put only what differs into [`cmake/launch/systems`](../../cmake/launch/systems).
   What only the Linux inside Windows can do goes there: `test races` hands itself over to WSL ([how](../development/COMMANDS.md#test-races-on-windows)).
3. Add its row to the table, and to each `no` the page, the file of the build or the issue that shows why.

## Example

| | Windows x64 |
|---|---|
| wrong | `no` |
| wrong | `no: the path of each source is in the profile` |
| right | `no: a recorded profile names each source by its whole path there ([why](../../cmake/ScfaPgoNames.cmake))` |

## Guard

[`CommandRules.EachSystemHasItOrAReason`](../../tests/launch/CommandRules.cpp) compares the table with the commands, the presets and the caches.

## Exception

The reason in the table. It goes when the system gets what it lacked.
