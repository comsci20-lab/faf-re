# Every tool version stands in one file

> Compilers, SDKs, build tools and libraries have their version, and the digest of what we download, in [`tools.cmake`](../../cmake/settings/tools.cmake), and **nowhere else**.

## Why

The versions of the compilers stood in many files, and nothing compared the copies ([#825](https://github.com/Draiget/scfa-re/issues/825)). Other tools came in whatever version was newest that day ([#872](https://github.com/Draiget/scfa-re/issues/872)).

## How

1. Take the newest stable release, on every platform. One that stays behind has its reason in `HELD`.
2. Change the row, digest included (else `SIGNED` or `UNCHECKED`, with the key or the reason): [Changing a version](../development/TOOLCHAINS.md#changing-a-version).
3. What reaches the simulation (a compiler, its C library, its math) goes up **alone**, with [recorded games](../development/PR_REPLAY_CHECK.md) on x64 and x86.
4. A document names the file, never the version.

## Example

```cmake
# wrong: in a script or a workflow
curl -LO https://example.org/tool-1.2.3.tar.xz

# right: tools.cmake
scfa_tool(LINUX tool RELEASE 1.2.3
  HELD "why not the newest"
  SHA256 linux-x64 <digest>)
```

## Guard

[`ToolRules.VersionsStandInOneFile`](../../tests/launch/ToolRules.cpp)

## Exception

A copy that a workflow [must write itself](workflows-take-versions-and-settings-from-their-source.md).
