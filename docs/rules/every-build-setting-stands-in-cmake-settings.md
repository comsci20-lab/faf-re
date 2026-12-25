# Every build setting stands in `cmake/settings`

> An option of the compiler or linker is one **row** in [`cmake/settings`](../../cmake/settings), with an answer for each system.

## Why

Each system had its own options in its own files. One that was lost on one system was seen by nobody ([#870](https://github.com/Draiget/scfa-re/issues/870)).

## How

1. Pick the file by [purpose](../development/BUILDING.md#settings).
2. Add a row. A system that does without gets `"-- <reason>"`.
3. A preset names a mode, never an option.

## Example

```cmake
# wrong: CMakeLists.txt, one system
add_compile_options(-ffp-model=precise)

# right: cmake/settings/exact.cmake
scfa_setting(floating-point compile "each operation is rounded as it is written" FOR engine
  WINDOWS /fp:precise
  LINUX -ffp-model=precise
  MACOS -ffp-model=precise
  ANDROID -ffp-model=precise)
```

## Guard

- [`OptimizeRules.TheOptionsStandInOnePlace`](../../tests/launch/OptimizeRules.cpp) finds an option elsewhere.
- [`ScfaCheckSettings.cmake`](../../cmake/ScfaCheckSettings.cmake) compares each build's real commands with the rows, before it compiles.

## Exception

What cannot be a row, such as an option of third-party code, is listed in [`OptimizeRules.cpp`](../../tests/launch/OptimizeRules.cpp) with its reason.
