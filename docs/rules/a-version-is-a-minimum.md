# A version is a minimum

> A build takes each tool **from its oldest proven version on**, and every newer one without a switch. No check asks for one exact version, and none has an upper end.

## Why

Who has a newer compiler, build tool or SDK than the project was refused, or had to find a switch, though it works. And a build that only knows one version hides what a newer one finds.

## How

1. The minimum is `FLOOR` in [`tools.cmake`](../../cmake/settings/tools.cmake). Only CMake's own stands a second time, in `cmake_minimum_required`, which no file can be read before; a test compares the two. `FLOOR` is the oldest version that has **really built** the game, never a guess.
2. Something that nobody brings himself has `NOFLOOR` with the reason: what `scfa` fetches by its digest, or a computer of GitHub.
3. Code asks `scfa_at_least`, or `scfa_too_old` to say it before a build. The message has the version found, the minimum and the line that installs it.
4. To raise it: what the older one lacks stands beside the row. To lower it: a build with that version, tests included.
5. A newer version fails? Cure the code. A limit is never the answer.

## Example

```cmake
# wrong
if(NOT found STREQUAL "1.2.3")

# right
scfa_at_least(LINUX tool "${found}" "the tool" "apt-get install tool")
```

## Guard

[`ToolRules.AVersionIsOnlyAMinimum`](../../tests/launch/ToolRules.cpp)

## Exception

- **`RELEASE` is one version**, with its digest: a workflow has to download something definite, and all players of a release get the same program. So `scfa package` stops with another compiler, glibc or NDK when it is given `--version <tag>` or the commit is a release. It limits no other build or package; `scfa health` only says that yours differs.
- **Lists with digests** (`requirements.txt` and the like) name what is downloaded, not what is allowed.
