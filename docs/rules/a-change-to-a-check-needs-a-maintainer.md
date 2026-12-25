# A change to a check needs a maintainer

> A pull request that changes a check, a build setting, a workflow or a reference result, takes out a test or silences a check, waits until a **maintainer** sets the label `guards: accepted`.

## Why

A pull request is tested with its own files, so it could weaken the check that judges it, and pass ([#871](https://github.com/Draiget/scfa-re/issues/871)).

## How

1. Say in the pull request what the check gets wrong, and what still finds the fault.
2. A maintainer reads the listed changes and sets the label.
3. A new push takes it off: what was read is no longer what would be merged.

## Example

| | `-Wno-unused` in a change about water |
|---|---|
| wrong | nobody mentions it |
| right | the text names the line and its reason |

## Guard

[`pr-guards.js`](../../.github/scripts/pr-guards.js) reads the pull request as text, from the base branch.

## Exception

- A pull request that only adds tests: a new test file, and new lines in a [`CMakeLists.txt`](../../tests/CMakeLists.txt) of `tests/` that take away, narrow or switch off none that was there.
- Owners, members and collaborators of the repository: the changes are listed, and do not stop the merge.
