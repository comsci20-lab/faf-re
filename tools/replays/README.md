# scfa_replays

Plays recorded games with `headless` and compares each beat with what the players recorded. `scfa test <how> replays` and `scfa profile` start it, and so do the workflows [Replay check](../../.github/workflows/replay-check.yml), [Replay parity](../../.github/workflows/replay-parity.yml) and [Parity prewarm](../../.github/workflows/parity-prewarm.yml). How those work, and the lists of games that it reads, is in [tools/parity-data](../parity-data/README.md).

It is a program of its own, without the engine: a change of the engine does not build it again, and a change of it needs no build of the game. What both have to read the same way comes from the engine's own sources: the head of a recording ([`FafReplay`](../../src/online/FafReplay.h)), JSON, SHA-256 and how a program is started.

## To start it by hand

```
cmake -P tools/replays/Build.cmake
build/replays-tool/scfa_replays shard --help
```

The first line takes half a minute once, and does nothing when no source of the program changed. The commands of `scfa` do it by themselves. GitHub builds it once in each run and hands it to the other jobs ([`.github/actions/replays`](../../.github/actions/replays/action.yml)).

| Command | What it does | Sources |
|---|---|---|
| `plan` | Picks the replays of a run (`core`, `extended`, `sample`, `nightly`, `all`, or some by their ids) and packs them into shards, one job each, by how long each should play. With `--reach` it only says whether they are long enough for a stretch | `Plan`, `Corpus` |
| `prewarm buckets`, `replays`, `assets`, `game` | Fill the caches from FAF: one request at a time, and only for what is missing | `Prewarm`, `Faf` |
| `pack retail`, `build`, `types`, `verify` | Cut the game's data down to what `headless` reads, and check that nothing of it is missing | `Pack`, `Zip` |
| `stage` | Gathers what the games of a plan need into one folder, for the jobs on Windows | `Stage` |
| `sets` | Makes the replays of [tests/replay_sets](../../tests/replay_sets/README.md) ready for the recorder of call hashes | `Stage`, `Prepare` |
| `shard` | Plays the replays of one shard, some at a time, and writes a line for each into `results.jsonl`. With `--stretch` it looks at a few beats only, and starts from a point that an earlier run saved. With `--perf` it times them, on Linux | `Shard`, `Prepare`, `Course`, `Stretch`, `Measure` |
| `report` | Merges the results, writes `report.md` and `report.json`, and fails for a new difference, crash or error | `Report` |
| `perf-report` | How fast the replays of a timed run (`shard --perf`) were, alone or against another run: `perf.md`, `perf.html`, `perf.json` and `perf.csv` | `PerfReport` |
| `charts` | Draws the charts of a whole run that the README shows | `Charts` |
| `runner` | Plays thousands of recordings on a computer at home, day and night, with a live console: [tools/replay-parity](../replay-parity/README.md) | `Home`, `HomePool`, `HomeGame`, `HomeRunner`, `HomeScreen`, `HomeCommands`, `HomeSystem` |
| `corpus login`, `export`, `build` | Lists the replays of a game version that may be played, by FAF's API, which wants a signed-in user | `Export`, `Api`, `Corpus` |

A verdict is read from the log of `headless` in [`Course.cpp`](Course.cpp). The tests are in [`tests/launch/ReplayToolTests.cpp`](../../tests/launch/ReplayToolTests.cpp) and [`ReplayRunnerTests.cpp`](../../tests/launch/ReplayRunnerTests.cpp): they need no game, as a small program stands in for `headless`.
