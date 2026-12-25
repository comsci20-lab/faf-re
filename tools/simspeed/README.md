# Sim-speed model

The prediction model of [issue #779](https://github.com/Draiget/scfa-re/issues/779): what sim speed a PC will get in a game, from the PC's probe curve and replays of similar games. Section numbers below are the issue's.

| File | What |
|---|---|
| `simspeed.py` | the model as functions: the engine's speed rules (4), throughput (4.4), mean and mixture p99 (5), the monotone probe curve (6), the prediction on a reference replay (7.2), and the series file reader |
| `report.py` | checks the model on replay series and writes `simspeed.md` and `simspeed.json` |
| `mkprobe.py` | writes the probe replay (6.1) for headless; `--vault <dir>` copies the probe's map folder into a vault |
| `probe.py` | turns one or more probe runs of one PC into its curve file: mean regular dispatch per unit step, the collections and G(H) |
| `predict.py` | predicts each PC's dispatch times on a replay from another PC's run and the two curves (7.2), and compares them with the PC's own run |
| `lobby.py` | the lobby's prediction (2, 7.2) and its reference file: `mkref` writes `data/scfa/simspeed/reference.txt` from Replay parity results, `check` prints what the lobby would show for some curves |
| `lobby_vectors.py` | the values `tests/sim/SimSpeedPredictTests.cpp` expects, so the engine's copy of the prediction stays this model |
| `test_simspeed.py`, `test_probe.py`, `test_lobby.py` | unit tests: `python -m unittest discover -s tools/simspeed -p "test_*.py"` |

## Data

Headless `--load-trace <file>` (docs/reference/SWITCHES.md) records, in the beat order of `--tick-times`, units, entities and Lua heap every 10 beats, each 70-tick Lua collection, and the driver's dispatch time per beat. With `SCFA_LUAGC_TIMING=1` the log has each collection's time.

The [Replay parity workflow](../../.github/workflows/replay-parity.yml) with `perf` and `load_trace` on plays each replay alone on a runner and stores one series file per passing replay in `results/series/<id>.json.gz` ([tools/parity-data/shard.py](../parity-data/shard.py), `write_series`): beat times, the load trace, the collections, the runner's CPU model and the game's lobby settings (players, map, M28AI, unit cap, map size, mass points). The report job runs `report.py` on them.

A local run checks the same way: `report.py --out <dir> <base>.lt` reads `<base>.tt`, `<base>.lt` and `<base>.log`.

## The cross-CPU test

The model's prediction (7.2) scales the regular part of a reference PC's dispatch times by the ratio of two probe curves at the beat's unit count and gives each collection beat the PC's own collection time, which assumes two PCs compare the same way in every game at a given unit count (7.3). `report.py` tests it on replays that two runs played on different CPU models: per game minute it takes the ratio of their median regular dispatch times, fits one ratio per unit-count bin over all replays, and reports how far each minute and each replay lies from it. Two Replay parity runs with the same `seed` and `sample` play the same replays; GitHub gives their jobs whatever runners are free, so pairs of CPU models come from that. Start the second run with `perf_base_run` set to the first run's id: its report then reads both runs' series.

## The probe

The probe's workload is the map script `data/scfa/maps/scfa_probe/scfa_probe_script.lua` on Hanna Oasis (the stock SCMP_028 map and save). Its replay holds no commands: the script adds units in steps of 500, 1,500, 3,000, 5,000 and 8,000 (60 % moving, 15 % in two blocks firing at each other, 25 % idle buildings, every unit invulnerable so the count holds), waits 30 ticks, measures 80 ticks and forces two Lua collections per step. It logs `PROBE STEP`, `PROBE GC` and `PROBE END` lines with their ticks.

Headless plays it like any replay: `mkprobe.py probe.scfareplay --vault <vault> --stock <SCMP_028 folder>` writes the replay and fills `<vault>/maps/simprobe` with the script, the scenario and copies of the stock map and save named `scfa_probe.scmap` and `scfa_probe_save.lua` (a vault folder is mounted only with all four files). The folder name differs from `scfa_probe` on purpose: a Windows build carries `data/scfa` mounted at `/scfa`, and its hooks would append the carried copy of the script to one at `/maps/scfa_probe`. Then

```
SCFA_LUAGC_TIMING=1 headless --replay probe.scfareplay ... /simworkers 0 --tick-times p.tt --load-trace p.lt /log p.log
python probe.py p [more runs of the same PC] --out pc.json
```

The game runs the same workload in the background with the console command `sim_Probe [curve file]` (or `/con "sim_Probe <file>"` at startup; `src/headless/SimProbe.h`). It reads the map from `/scfa/maps/scfa_probe`, loads it with a session loader of its own, stores its curve as the `SimProbeCurve` preference and the regular beat at 5,000 probe units, in tenths of a millisecond, as `CPUBenchmark`, and stops when a game session begins, the lobby prefetches a map or the dedicated server loads its map. It doesn't start while a game's session or map load runs: the two loaders share process-wide load state. A run that measured no step (the script missing, for one) logs `simprobe: failed` and writes nothing.

In the Replay parity workflow with `perf` and `load_trace`, each job plays the probe three times before its replays and keeps the runs in `results/probe/` with the runner's CPU model. `report.py` merges them into one curve per CPU model, lists it, and for each pair of CPU models in section 7.3 puts the probe's ratio next to the games' ratio: at the 5,000-unit step (the value the game stores) and over all steps.

`probe.py --reference <curve>` checks each step against a reference run of the same probe: the workload is the same on every PC, so the ratio of a run's beat to the reference's same beat stays level through a step unless something else took the core.

## Timing a real game

The game's `/simspeedtrace <file>` (docs/reference/SWITCHES.md) writes a game's pacing: every dispatch with the time it ended and every beat the display took with the game's rate then.

## The lobby

The lobby's value replaces FAF's CPU score in both lobby screens (`data/scfa/modules/lua/ui/lobby/simspeed.lua`). The game measures the PC in the background when it has no fresh curve: on first launch, with another build, CPU or CPU count, after 30 days, or when the player clicks the benchmark button (or their own sim-speed cell in our lobby screen). FAF's `CPUBenchmark` lobby message carries the value as `Result` and the curve as `Curve`; the host passes the curves on as `Curves`.

From every player's curve, `ScfaSimSpeed_Predict` (`src/headless/SimSpeedPredict.h`) plays the ten reference games most like the lobby's (map size, armies, AI) through 7.2 and the engine's speed rules, and the slot shows the range the speed runs through, from the lowest speed any of them holds for 10 game seconds to the speed the game settles on ("-1..+0"), over a bar that fills with the share of them that keep +0. The tooltip adds the chance of dropping below +0 (how many of the ten do), when the slowdown starts and how much of the game stays below +0, game time per real time under the network pacing, the p99 beat, and a note that all of it is a model's estimate. The whole game takes, beat by beat, its slowest player's dispatch time and lowest advertised speed.

The reference file holds, per reference replay and dispatched beat, the regular part of the dispatch time over the runner's own probe curve at that beat's units, two characters a beat; which beats ran a collection; and units and Lua heap every 10 dispatched beats. A Replay parity run with `perf` and `load_trace` makes it:

```
gh run download <run> -p "results-*" -D runs/<run>
python tools/simspeed/lobby.py mkref runs/<run>/results-* --out data/scfa/simspeed/reference.txt --note "Replay parity run <run>"
```
