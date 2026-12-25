# Workflows take versions and settings from their source

> A workflow writes **no** version, no digest and no option of a build. It calls an action, a preset or a command that reads them.

## Why

Four workflows downloaded the Windows compiler in seven places, none compared its digest, and a change had to be made seven times ([#872](https://github.com/Draiget/scfa-re/issues/872)).

## How

- **Tools:** the actions in [`.github/actions`](../../.github/actions) install them from [`tools.cmake`](../../cmake/settings/tools.cmake).
- **Options:** a preset or `scfa` takes them from [`cmake/settings`](../../cmake/settings).

## Example

```yaml
# wrong
- run: pip install pillow && cmake -B build -DCMAKE_CXX_FLAGS=-O2

# right
- uses: ./.github/actions/python
- run: sh scfa build release
```

## Guard

- [`ToolRules.VersionsStandInOneFile`](../../tests/launch/ToolRules.cpp)
- [`ToolRules.WorkflowsWriteNoOption`](../../tests/launch/ToolRules.cpp)

## Exception

What GitHub reads before any step runs: the runner's label, a container's image, the default of an input. They are [copies that a test compares](every-fact-has-one-source-of-truth.md).
