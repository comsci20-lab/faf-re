# Sim-speed model

The prediction model of [issue #779](https://github.com/Draiget/scfa-re/issues/779): what sim speed a PC will get in a game, from the PC's probe curve and replays of similar games. Section numbers below are the issue's.

| File | What |
|---|---|
| `simspeed.py` | the model as functions: the engine's speed rules (4), throughput (4.4), mean and mixture p99 (5), the monotone probe curve (6), the prediction on a reference replay (7.2), and the series file reader |
| `report.py` | checks the model on replay series and writes `simspeed.md` and `simspeed.json` |
| `mkprobe.py` | writes the probe replay (6.1) for headless; `--vault <dir>` copies the probe's map folder into a vault |
| `probe.py` | turns one or more probe runs of one PC into its curve file: mean regular dispatch per unit step, the collections and G(H) |
| `predict.py` | predicts each PC's dispatch times on a replay from another PC's run and the two curves (7.2), and compares them with the PC's own run |
| `lobby.py` | the lobby's prediction (2, 7.2) and its reference file: `mkref` writes `data/scfa/simspeed/reference.txt` from Replay parity results, `check` prints what the lobby would show for some curves, `validate` predicts each reference game from the others |
| `lobby_vectors.py` | the values `tests/sim/SimSpeedPredictTests.cpp` expects, so the engine's copy of the prediction stays this model |
| `test_simspeed.py`, `test_probe.py`, `test_lobby.py` | unit tests: `python -m unittest discover -s tools/simspeed -p "test_*.py"` |

## Data

Headless `--load-trace <file>` (docs/reference/SWITCHES.md) records, in the beat order of `--tick-times`, units, entities and Lua heap every 10 beats, each 70-tick Lua collection, and the driver's dispatch time per beat. With `SCFA_LUAGC_TIMING=1` the log has each collection's time.

The [Replay parity workflow](../../.github/workflows/replay-parity.yml) with `perf` and `load_trace` on plays each replay alone on a runner and stores one series file per passing replay in `results/series/<id>.json.gz` ([tools/replays/Measure.h](../replays/Measure.h)): beat times, the load trace, the collections, the runner's CPU model and the game's lobby settings (players, map, M28AI, unit cap, map size, mass points). The report job runs `report.py` on them.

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

The game runs the same workload in the background with the console command `sim_Probe [curve file]` (or `/con "sim_Probe <file>"` at startup; `src/headless/SimProbe.h`). It reads the map from `/scfa/maps/scfa_probe`, loads it with a session loader of its own, stores its curve as the `SimProbeCurve` preference and the same curve on the scale of FAF's CPU score as `CPUBenchmark`, and stops when a game session begins, the lobby prefetches a map or the dedicated server loads its map. It doesn't start while a game's session or map load runs: the two loaders share process-wide load state. A run that measured no step (the script missing, for one) logs `simprobe: failed` and writes nothing.

The game's probe takes at most 60 seconds. When they are up, the steps passed by then are the curve, with a step cut short counting from 40 regular beats on; fewer than three steps are a failure. When a whole run is over and a step of 2 ms or more was uneven (below), it plays the whole workload again from the empty map, if another run of the same length still fits, and takes every step from the run where it was faster. The second run can't start at the uneven step: a step's cost depends on the fighting before it. It counts for even steps too, because work that lasts through a step slows both its halves alike.

In the Replay parity workflow with `perf` and `load_trace`, each job plays the probe three times before its replays and keeps the runs in `results/probe/` with the runner's CPU model. `report.py` merges them into one curve per CPU model, lists it, and for each pair of CPU models in section 7.3 puts the probe's ratio next to the games' ratio: at the 5,000-unit step (the value the game stores) and over all steps.

A step is uneven when the means of its two halves differ by more than 15 %, which another program taking the core causes. The workload changes through a step too, by up to 18 % on an idle PC, so the second half is first divided by the change every PC has, `HALVES_TREND` in `probe.py` and `kHalvesTrend` in `SimProbeMeasure.cpp`: the median over 60 runs on 20 CI machines. After a change of the probe's map script or of the game data it runs with, measure it again with `probe.py --trend <runs>`. `probe.py --reference <curve>` compares beat by beat with another run of the same probe instead.

The game times its collections as the log does: while a load trace is on, the sim thread adds up each full collection's mark and sweep time (`lua::GcMeasureSimCollections`), and the dispatch's record holds them with the heap the collection started from.

## Timing a real game

The game's `/simspeedtrace <file>` (docs/reference/SWITCHES.md) writes a game's pacing: every dispatch with the time it ended and every beat the display took with the game's rate then.

## Reports from players

A player who turns on `telemetry_SimSpeed` sends a report after each played game (`src/headless/SimSpeedReport.h`, fields in docs/reference/SWITCHES.md "Sim-speed reports"): the curve, the kind of game, and the same outcome the prediction names. The prediction isn't in the report: `lobby.py` makes it from the report's curve, correction and game.

## The lobby

The lobby's value replaces FAF's CPU score in both lobby screens (`data/scfa/modules/lua/ui/lobby/simspeed.lua`). The game measures the PC in the background when it has no fresh curve: on first launch, with another build, CPU or CPU count, after 30 days, or when the player clicks the benchmark button (or their own sim-speed cell in our lobby screen). FAF's `CPUBenchmark` lobby message carries the curve as `Curve`, which the forecast reads, and as `Result` the number on FAF's scale, which FAF's own lobby draws and which stands behind an observer's name (`C:`); the host passes the curves on as `Curves`.

FAF's score is the time of a Lua loop in 1/100 s (0 fastest, 450 slowest on its bar), so it can only be matched roughly, here by five times the regular beat at 5,000 probe units in ms. On three PCs FAF's score was 3.3 to 4.9 (Core i9-10980XE desktop, timed in the original game), about 7.5 (Xeon Gold 6144) and about 7.1 times (Xeon E5-2690 v2) that beat. The two servers can't run the original game: their figures are this engine's time for the loop, times 1.32, as the i9 had it. No AMD or newer processor was timed. A `CPUBenchmark` from the builds of December 2026, ten times the beat, is replaced as soon as the lobby asks for this PC's curve; a score FAF measured itself stays until the next probe.

From every player's curve, `ScfaSimSpeed_Predict` (`src/headless/SimSpeedPredict.h`) plays the ten reference games most like the lobby's (map size, armies, AI) through 7.2 and the engine's speed rules. Games as far from the lobby's as the tenth share the places left for them, each with the same part of a weight, so more than ten can take part and the file's order decides nothing. The slot shows the range the speed runs through, from the lowest speed any of them holds for 10 game seconds (a game that shares its place counts from half a place on) to the speed the game settles on ("-1..+0"), over a bar that fills with the share of them that keep +0. The tooltip adds the chance of dropping below +0 (how many of the ten do), when the slowdown starts and how much of the game stays below +0, game time per real time under the network pacing, the p99 beat, and a note that all of it is a model's estimate. The whole game takes, beat by beat, its slowest player's dispatch time, paced by the lowest speed any player advertises. `simspeed.game_throughput` runs every client's issue thread, sim and display separately, with the commands' delivery between them, and is what that shortcut is checked against.

The reference file holds, per reference replay and dispatched beat, the regular part of the dispatch time over the runner's own probe curve at that beat's units, two characters a beat; which beats ran a collection; and units and Lua heap every 10 dispatched beats. A Replay parity run with `perf` and `load_trace` makes it:

```
gh run download <run> -p "results-*" -D runs/<run>
python tools/simspeed/lobby.py mkref runs/<run>/results-* --out data/scfa/simspeed/reference.txt --note "Replay parity run <run>"
```

After a new reference file, or a change to the compact format, write the compact form that `ui_SimSpeedCompact 1` reads (`src/headless/SimSpeedCompact.h`), `data/scfa/simspeed/reference.bin`: run `scfa_sim_speed_predict_tests` once with `SCFA_SIMSPEED_WRITE=1` in the environment. Without the variable the same program fails when the two files don't fit each other.

`mkref` keeps every replay played to its last beat and draws 65 of them by a hash of their id. The draw looks at nothing about the games on purpose: a set that favours the games with the most units promises slowdowns too often. Armies and AI come from the replay's header, civilians left out, as the lobby counts them. A run older than those fields needs its replay files (`--replays <dir>`).
