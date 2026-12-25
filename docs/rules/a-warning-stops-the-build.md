# A warning stops the build

> A warning of the compiler or the linker is an **error** in our code, on every system. So is every warning of CMake.

## Why

One warning was an error. The others scrolled by ([#870](https://github.com/Draiget/scfa-re/issues/870)).

## How

1. Correct the code.
2. Wrong for the whole engine? A row in [`strict.cmake`](../../cmake/settings/strict.cmake), with the reason.
3. Wrong at one place? Off there, with the reason.
4. The build is right, but somebody has to know what it chose? `message(NOTICE "NOTE: ...")`, which the commands repeat at the end.

## Example

```cmake
# wrong: no reason, one system
add_compile_options(-Wno-invalid-offsetof)

# right: strict.cmake
# The layout static_asserts use offsetof on types that aren't standard layout.
scfa_setting(warnings-off compile "what the engine cannot follow yet" FOR ours ...)
```

## Guard

[`ScfaCheckSettings.cmake`](../../cmake/ScfaCheckSettings.cmake) stops a build whose commands let warnings pass. [`OptimizeRules.EachPresetStopsAtAWarningOfCMake`](../../tests/launch/OptimizeRules.cpp) finds a preset that lets one of CMake pass. [`ScriptRules.NoWarningOfOursStopsNothing`](../../tests/launch/ScriptRules.cpp) finds a `message(WARNING)`. The commands refuse an option that no file reads, where [CMake can tell](../../cmake/launch/steps.cmake).

## Exception

Third-party code. Each line that switches a warning off [needs a maintainer](a-change-to-a-check-needs-a-maintainer.md).
