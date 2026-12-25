# A test is seen failing before it counts

> A test counts after somebody saw it **fail** on its fault. A rule in [`tests/launch`](../../tests/launch) plants that fault at every run.

## Why

A check that looks at nothing passes too. One passed on a build with the very fault it is for ([#640](https://github.com/Draiget/scfa-re/issues/640)).

## How

1. Run the test without the fix. It fails, and its message names the fault.
2. Run it with the fix.
3. Put the failure into **Evidence** of the pull request.

## Example

```cpp
// wrong alone: passes when the rule reads no file
ExpectKept(PresetsThatDecideAlone);

// right: with this beside it
ExpectFound(PresetsThatDecideAlone, Planted(Checkout(), kPresets, from, to), kPresets, part);
```

## Guard

[`GuideRules.EachRuleIsSeenFailing`](../../tests/launch/GuideRules.cpp) finds a rule without it. For other tests the reviewer asks.

## Exception

None.
