# A rule file is named by its rule

> The name of a file here is the **whole rule**: a sentence in the present tense, understood without opening it.

## Why

People, searches and AI assistants see the names first, and often nothing else.

## How

1. Write the sentence with its verb: lower case, hyphens, at least four words.
2. Use the words that somebody would search for.
3. No numbers, no abbreviations, nothing that only sorts, such as `misc` or `guidelines`.
4. One rule, one file.
5. The rule changes: rename the file, and its links.

## Example

| | Name | |
|---|---|---|
| wrong | `warnings` | demands nothing |
| wrong | `rule-07-warning-guidelines` | a number and a drawer |
| right | `a-warning-stops-the-build` | who does what |

## Guard

[`GuideRules.EachRuleFileIsNamedByItsRule`](../../tests/launch/GuideRules.cpp): form, verb, title, and the link in [Rules](../../CONTRIBUTING.md#rules).

## Exception

None. A reader judges:

- [ ] Does somebody who knows only the name keep the rule?
