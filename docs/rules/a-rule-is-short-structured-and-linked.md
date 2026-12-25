# A rule is short, structured and linked

> A rule file has **six parts** in one order, says each fact once, links what it names, and is compressed before the review.

## Why

Each word costs people time and AI assistants tokens, and hides the condition that counts. A copied fact is wrong after the next change.

## How

1. Order: the rule as a quote, **Why**, **How**, **Example**, **Guard**, **Exception**.
2. The meaning picks the form, never decoration:

   | Meaning | Form |
   |---|---|
   | an order | numbered steps |
   | a set | bullets |
   | the same attributes | table |
   | what one types | code, wrong beside right |
   | the deciding word | bold |
   | long evidence | `<details>` |
   | a flow, a dependency | `mermaid` |

3. Link each file, test, issue and source at its most exact place. For a version, link the file that has it.
4. Compress: strike each word, line and example whose absence changes nothing. **Never** a condition, a number or an exception.

## Example

| | Text |
|---|---|
| wrong | It is generally recommended that all warnings should be fixed. |
| right | A warning stops the build. |

## Guard

[`GuideRules.EachRuleFileIsShortStructuredAndLinked`](../../tests/launch/GuideRules.cpp): parts, size, links and where they lead, bare paths, versions. [`GuideRules.EachRuleHasItsGuard`](../../tests/launch/GuideRules.cpp): the guard is there, and its message names the file.

## Exception

None. A reader judges, from the file alone:

- [ ] What is the rule, and why?
- [ ] What do I do?
- [ ] What stops me if I do not?
