# Toolchains

Every version stands once, in [`cmake/settings/tools.cmake`](../../cmake/settings/tools.cmake): one row for each tool and system (`scfa_tool`), each library (`scfa_library`) and each image of a server (`scfa_image`). Everything else reads it there ([the rule](../rules/every-version-stands-in-one-file.md)).

**Why:** all players of a game have to compute the same simulation, so a release, its checks and a rebuilt commit need the same compiler and C library. Before, the versions stood in more than twenty files, and nothing compared the copies ([#825](https://github.com/Draiget/scfa-re/issues/825), [#872](https://github.com/Draiget/scfa-re/issues/872)).

## What a row says

| Word | Meaning |
|---|---|
| `RELEASE` | what the workflows download and a release is built with |
| `FLOOR` | the oldest that a build of your own takes. [Each newer one is right](../rules/a-version-is-a-minimum.md) |
| `NOFLOOR` | why no computer brings its own |
| `NEWEST` | where the weekly look asks for the newest one |
| `HELD` | why the row is not the newest, or why nobody asks |
| `SHA256` | the digest of what is downloaded, for each platform; `pypi-<platform>` for a package of Python; `any` or a name of its own for a library |
| `LICENSE`, `FOR` | a library's licence, and what it does here |
| `URL`, `MIRROR`, `FOLDER`, `FILE` | where a library comes from, with `<release>` in place of the version |
| `PATCH` | a file of [`dependencies/patches`](../../dependencies/patches), applied in the order of the lines |
| `SUBMODULE`, `COMMIT` | the folder and the commit that Git has for it, in place of an address |

## Who reads it

| Reader | How | What it does with it |
|---|---|---|
| the toolchain files, `ccache`, the linters, `format` | `scfa_tool_of` in [`ScfaTools.cmake`](../../cmake/ScfaTools.cmake) | configure refuses a compiler, glibc or NDK that is older than `FLOOR` |
| [`ScfaDependencies.cmake`](../../cmake/ScfaDependencies.cmake) and others that fetch a library | `scfa_library_of` in [`ScfaTools.cmake`](../../cmake/ScfaTools.cmake) | fetches, compares the digest, unpacks and patches |
| [the Android app](../../android/app/build.gradle.kts), [`map_java.py`](../../android/map_java.py), [`website.py`](../../tools/docs/website.py) | read the row as text | the SDK, Java, and the library that draws diagrams |
| [`tools/linux/toolchain.sh`](../../tools/linux/toolchain.sh) | read the row as text | installs what is missing or too old |
| the workflows | the actions in [`.github/actions`](../../.github/actions) | install what a build needs and name the caches |
| a script | `cmake "-DTOOL=LINUX llvm RELEASE" -P cmake/ScfaTools.cmake` | prints one value |

| Action | Gives a job |
|---|---|
| [`tools`](../../.github/actions/tools/action.yml) | the versions as outputs; on a Mac it chooses the newest Xcode with the clang of `RELEASE`, or stops and says which ones there are |
| [`python`](../../.github/actions/python/action.yml) | Python, and packages in the versions of the file |
| [`windows-build`](../../.github/actions/windows-build/action.yml) | LLVM, checked against its digest, Ninja, and the downloads in the cache |
| [`android-build`](../../.github/actions/android-build/action.yml) | the NDK and Ninja |

- **`uses: $/.github/actions/<name>`** takes the action from [the workflow's own commit](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax#jobsjob_idstepsuses), not from the checkout.
- **Replay check and Nightly release build other commits** and pass `commit:`, so that each is built with its own versions. Its file is read as text and never run: these jobs have rights that the commit's author does not have.
- **Nightly release needs `scfa` in that commit,** which makes its packages. An older one is not built.
- **What GitHub reads before any file** is a copy in the workflow: the label of a runner, the image of a container, the default of an input. A test compares each copy with its row.
- **Actions and packages with a lock file** are raised by [Dependabot](../../.github/dependabot.yml), one pull request a week for each kind.

## Changing a version

1. Change the row, with its `SHA256`: fetch the file twice and compare, or take the digest that its project signs. A tool from a signed archive has the key in `SIGNED`; one that nobody here can compare has the reason in `UNCHECKED`. For `LINUX image` also `LINUX glibc`, and the copies that the tests then list. An image has its copies in the folders of `tools`, and Go also in [`go.mod`](../../tools/go.mod). A submodule is moved in Git too.
2. **A row under "What decides the simulation's bits"** is a pull request of its own. The golden math, the x87 tests and [recorded games](../../CONTRIBUTING.md#sim-parity-the-rule-that-decides-most-reviews) have to stay equal. A stored profile that the new compiler does not read is recorded again (`scfa profile`).
3. **Any other row** takes the newest stable release. One that has to wait gets `HELD` with the reason.

[`tool-updates.yml`](../../.github/workflows/tool-updates.yml) looks each week for newer releases, and for images whose tag has another digest by now, and keeps one issue with them. It changes nothing by itself.

## What guards it

| Test in [`ToolRules.cpp`](../../tests/launch/ToolRules.cpp) | Fails when |
|---|---|
| `VersionsStandInOneFile` | a version stands in a second place; a workflow installs a package, a compiler or a list of dependencies by hand, or uses an action without its commit |
| `WorkflowsWriteNoOption` | a workflow gives a build an option that belongs to [`cmake/settings`](../../cmake/settings) |
| `Programs.ABuildTakesTheFirstToolThatIsNewEnough` | a folder that is too old hides a newer one, a release candidate counts as its release, or a package with the version of a release is made with another tool than `RELEASE` |
| `Programs.ABuildFindsTheXcodeWithItsCompiler` | a Mac has an Xcode that is new enough, and a build takes the active one that is too old ([#827](https://github.com/Draiget/scfa-re/issues/827)) |
| `Programs.AScriptStartsOnlyWithAPythonThatIsNewEnough` | a script fails somewhere inside with a Python older than `FLOOR`, and nothing says why ([#1014](https://github.com/Draiget/scfa-re/issues/1014)) |
| `CopiesInWorkflowsAreEqual` | a copy differs from its row, or a script asks for another oldest CMake |
| `AChosenCommitBringsItsContainer` | a workflow that builds a commit of somebody's choice takes its container from another commit |
| `AVersionIsOnlyAMinimum` | something asks for one exact version, or has an upper end |
| `EachRowIsKeptUpToDate` | a row lacks `FLOOR` or `NOFLOOR`, a digest, or both `NEWEST` and `HELD` |
| `NobodyRunsTheFile` | something includes the file in place of reading it |

| Test in [`VersionRules.cpp`](../../tests/launch/VersionRules.cpp) | Fails when |
|---|---|
| `EachVersionHasOneHome` | a download, an image, an installed package, an SDK, a digest or a text has a version that is neither in a row nor in a list that Dependabot raises. Also for a kind of list, or a place that downloads, which nobody has named there |
| `OnlyTheChangeIsLookedAt` | a change of one file makes it read the others too; it reads all when the rows change, and on master |
| `EachLibraryIsToldInFull` | a row lacks its licence, purpose, source or patch, a project has two rows, or a submodule is at another commit than its row |

What a workflow has to write itself has a row `scfa_workflow_writes` at the end of the file, with the reason.
