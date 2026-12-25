# From nothing to your first pull request, fast

For somebody who has never built this project. Each step names the **smallest command** that proves what you did. [BUILDING.md](BUILDING.md) has the settings of a build, [COMMANDS.md](COMMANDS.md) the reasons.

## Start from nothing

1. **Get the code**, with `git` installed:

   ```sh
   git clone https://github.com/Draiget/scfa-re.git
   cd scfa-re
   ```

2. **Install the tools** of your system in this folder: [macOS](../../README.md#macos-apple-silicon), [Linux](../../README.md#linux-1), [Windows](../../README.md#windows-1). Where those steps clone too, you have it already.
3. **Make the command yours,** once. In `cmd` it is `scfa path`, everywhere else:

   ```sh
   ./scfa path
   ```

4. **Check, build, play,** in a new terminal. From here on it is the same line in every shell and on every system:

   ```sh
   scfa health
   scfa build dev
   scfa play dev
   ```

| Command | All is right when it says | First time | Again |
|---|---|---|---|
| `health` | `This machine can build.`; else what is missing and the line that installs it | seconds | seconds |
| `build`, the game | `Done in ... s` in a script, the end of Ninja in a terminal | 14 min on Windows with 4 cores | 21 s |
| `play`, the same build and the game's start | the game's window. It needs *Forged Alliance* and the files of [FAF's client](https://faforever.com) | as `build` | as `build` |

The first build also makes libraries from source. The times are those of `release`, from GitHub's computer with 4 cores; more cores are faster.

**Conclusion:** you need no `cmake` line and no setting. When `health` is content, this computer has all that a build needs; the first one also needs the network.

## The daily loop

| I changed | Run | What it does, or takes |
|---|---|---|
| anything, and I only want to know that it compiles | `scfa build dev` | compiles the changed files, links the game |
| the engine's C++ | `scfa test dev -R <name>`, the tests of that part; `scfa play dev` to see it | compiles the changed files, links the tests |
| a header that many files include | the same | compiles all of them |
| Lua in `data/scfa` | `scfa test dev -R lua`, then `scfa play dev` | no C++ to compile |
| an effect, `*.fx` in `data/scfa` | `scfa test dev -R water_detail_patch` for `water_hd.fx`; then `scfa play dev`, as only the game shows the picture | no C++ to compile |
| a test | `scfa test dev -R <name>` | compiles that test, links it |
| a build setting, a command, a rule | `scfa check check-files`, then `scfa test dev -R launch` | 3 s, then all rules of the settings and the commands |
| a script or a workflow | `scfa format`, then `scfa test dev scripts` | 1 s each; half a minute after a change of a linter's own settings, which looks at all files |
| a document | `scfa check check-files`, then `scfa test dev -R launch` | seconds, on Linux as long as the rules take to compile; then the rules of the guides, among all the others |
| what the simulation computes | all of the above, and `scfa test release replays` | [see there](../../CONTRIBUTING.md#sim-parity-the-rule-that-decides-most-reviews) |

- **Names of tests:** `scfa test dev -N` lists them. Only what failed last time: `scfa test dev --rerun-failed`.
- **`dev` in every line:** the game and the tests share its build folder, and it leaves out the optimization across files (ThinLTO) and the recorded profile, which only the speed of the finished game needs. [What the kinds differ in](COMMANDS.md#which-command-and-when).
- **The first `test` is long:** all the engine's tests link then.
- **Not for the speed:** compare speeds with `release` only.

**Conclusion:** one small test for each change, and everything once, before the push. [All commands](COMMANDS.md#which-command-and-when), by what you want to do.

## Which build for what

| Build | For | Not for |
|---|---|---|
| `dev`, the same for all commands | your day: trying an edit in the game and in the tests | measuring speed, and the last run before a push: a warning does not stop it |
| `release` of `play`, `build` and `test replays` | playing, and measuring speed | stepping through code: variables are optimized away |
| `debug`, the same for all commands | a debugger, or a fault that `release` does not show | measuring, or a game with others: it is slow |
| `test release` | tests; `test races` and `test memory` find what a test cannot see | playing |
| `package` | the packages that people download | **your day:** it takes nothing from the cache of compiled code, and builds and looks into a whole package |

## What makes it fast by itself

- **Only what changed is built.** Keep your build folders; a second `build` without a change takes seconds.
- **Compiled code is kept** by [`ccache`](../reference/SWITCHES.md#compiler-cache), for all your checkouts. After a branch switch most files come from there.
- **Downloads, libraries and drawn pictures are kept once** for all [checkouts of your user](../reference/SWITCHES.md#shared-cache).
- **A second topic,** beside the first: `git worktree add ../my-topic`, and build there. It takes what is the same from the cache.

| What throws it away | Instead |
|---|---|
| `scfa clean` | `scfa clean unused` deletes only what no checkout uses |
| other settings with `-D`, or another preset in the same folder | the profile of a command: each has its own folder |
| another compiler, or an update of Xcode | nothing: old objects would be wrong |

**Is the cache hit?** `ccache --zero-stats`, build, `ccache --show-stats`: a second worktree of the same commit has nearly all hits.

## Your first pull request

1. **A copy of yours:** [fork the project](https://github.com/Draiget/scfa-re/fork) on GitHub. In your checkout, with your name there in the place of `YOUR-NAME`:

   ```sh
   git remote add fork https://github.com/YOUR-NAME/scfa-re.git
   git switch -c my-topic
   ```

2. **Your part is right:** `scfa test release -R <name>`, as in [the daily loop](#the-daily-loop).
3. **The replays:** a change to anything besides documents and GitHub's own files needs [at least 3 on x64 and 3 on x86](PR_REPLAY_CHECK.md#which-replays), more for the simulation. The x86 game runs on Windows.
4. **One commit** for one topic. Its title says what kind of change it is ([titles](../../CONTRIBUTING.md#commits-and-pull-request-titles)). `git status` shows first what goes in:

   ```sh
   git add --all
   scfa format
   git add --all
   git commit
   ```

5. **What GitHub will run:** `scfa check` goes on after a fault and names all of them at the end. Correct **all**, then repeat only those parts.
6. **Push once**, and open the link that git prints:

   ```sh
   git push -u fork my-topic
   ```

7. **Fill in the text** that the page shows: [evidence, sim impact, the replays you played](../../CONTRIBUTING.md#what-every-pull-request-needs). Save it to a file first, and `scfa check pr-sim-impact --body <file>` says what it lacks.

Each push to a pull request starts builds on Windows, Linux, Android and macOS, on computers that all contributors share. One that is not ready makes others wait, and tells you nothing that `check` did not know. What only GitHub can run, `check` names.

**Conclusion:** the same small test as every day, the replays, `check`, one push.

## Slow or red

| You see | Do |
|---|---|
| a build that stops in its first step | `scfa health` |
| `Failed after ... s` | open the log that the line names, in `tmp/logs` |
| everything is compiled again | see [what throws it away](#what-makes-it-fast-by-itself); `health` says why there is no cache |
| the disk is full | `scfa clean unused`, with `--dry-run` to look first |
| one part of `check` is red | `scfa check <part>` repeats only that |
| slower than the tables above | another program uses the processor, or memory is short: `health` says how many jobs fit |
