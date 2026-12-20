# Sim-speed model

The prediction model of [issue #779](https://github.com/Draiget/scfa-re/issues/779): what sim speed a PC will get in a game, from the PC's probe curve and replays of similar games. Section numbers below are the issue's.

| File | What |
|---|---|
| `simspeed.py` | the model as functions: the engine's speed rules (4), throughput (4.4), mean and mixture p99 (5), the monotone probe curve (6), the prediction on a reference replay (7.2), and the series file reader |
| `report.py` | checks the model on replay series and writes `simspeed.md` and `simspeed.json` |
| `test_simspeed.py` | unit tests: `python -m unittest discover -s tools/simspeed -p "test_*.py"` |

## Data

Headless `--load-trace <file>` (docs/SWITCHES.md) records, in the beat order of `--tick-times`, units, entities and Lua heap every 10 beats, each 70-tick Lua collection, and the driver's dispatch time per beat. With `SCFA_LUAGC_TIMING=1` the log has each collection's time.

The [Replay parity workflow](../../.github/workflows/replay-parity.yml) with `perf` and `load_trace` on plays each replay alone on a runner and stores one series file per passing replay in `results/series/<id>.json.gz` ([tools/parity-data/shard.py](../parity-data/shard.py), `write_series`): beat times, the load trace, the collections, the runner's CPU model and the game's lobby settings (players, map, M28AI, unit cap, map size, mass points). The report job runs `report.py` on them.

A local run checks the same way: `report.py --out <dir> <base>.lt` reads `<base>.tt`, `<base>.lt` and `<base>.log`.

## The cross-CPU test

The model's prediction (7.2) scales the regular part of a reference PC's dispatch times by the ratio of two probe curves at the beat's unit count and gives each collection beat the PC's own collection time, which assumes two PCs compare the same way in every game at a given unit count (7.3). `report.py` tests it on replays that two runs played on different CPU models: per game minute it takes the ratio of their median regular dispatch times, fits one ratio per unit-count bin over all replays, and reports how far each minute and each replay lies from it. Two Replay parity runs with the same `seed` and `sample` play the same replays; GitHub gives their jobs whatever runners are free, so pairs of CPU models come from that. Start the second run with `perf_base_run` set to the first run's id: its report then reads both runs' series.
