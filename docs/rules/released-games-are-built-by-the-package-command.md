# Released games are built by the package command

> `scfa package` makes every package that people download. **No workflow packs one itself.**

## Why

Each system's release named its own preset, and nothing compared them: one of five games was fully optimized ([#869](https://github.com/Draiget/scfa-re/issues/869)).

## How

1. What a package holds: its file in [`cmake/launch/release`](../../cmake/launch/release).
2. How it is built: its preset `release-<package>` in [`CMakePresets.json`](../../CMakePresets.json).
3. The workflow only calls the command.

## Example

```yaml
# wrong
- run: tar -cJf game.tar.xz build

# right: the same package as on your computer
- run: sh scfa package game --target linux-x64
```

## Guard

[`ReleaseRules.OnlyTheCommandMakesAPackage`](../../tests/launch/ReleaseRules.cpp) reads the workflows.

## Exception

None.
