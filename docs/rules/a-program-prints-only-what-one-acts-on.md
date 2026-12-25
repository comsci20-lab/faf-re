# A program prints only what one acts on

> A command, tool, test or check of the project says **what it does, how it ended and what to do next**. Everything else goes to a file. Each line on the screen costs people time and AI assistants tokens.

## Why

The one line that counts is lost among hundreds that say that all is well. An assistant pays for each of them again with every further step.

## How

1. **Start:** one line, the command in full. A second one only for what is not done here, or changes something outside the build folder.
2. **Success:** one line with the count and the time. No list of what passed.
3. **Failure:** only what failed: its name, the first line of the fault, the file with the rest, the line that repeats only that. At most ten, then their number. In a workflow, whose files nobody can open, the first three stand there whole.
4. **Warning:** once, when somebody has to act on it. Else into the file.
5. **Progress:** in a terminal, one line that is rewritten. Elsewhere none; in a workflow a sign of life every few minutes.
6. **More** only when asked for: `--dry-run`, `--json`, the file.

Never leave out a failure, a part that did not run, or a change outside the build folder.

## Example

| | Output of a test run |
|---|---|
| wrong | 134 lines `Passed`, a note on the SDK, the whole log of the one that failed |
| right | `failed: 1 of 134, net_tests: port in use. Log: <file>. Again: <command>` |

## Guard

[`PartRules.OutputIsShort`](../../tests/launch/PartRules.cpp) counts what a step of `scfa` prints without a terminal: a success, one failure, forty failures, a refusal and the help. Its limits: success 1 line, a failure 2, forty failures 15 lines and 1536 bytes, a refusal 3.

A program outside `scfa` is not counted by a test yet.

## Exception

- **A program whose output is its result**, as a report or a comparison: whole, but nothing beside it.
- **A build or test started without `scfa`:** what CMake, Ninja and CTest print.
