# Performance

The rebuilt x64 engine plays the same games as retail `ForgedAlliance.exe`, bit for bit, and simulates a 12-player game **2.16 times as fast** with 4 sim worker threads (1.65 times on one thread), measured 11/12/2026.

> [!IMPORTANT]
> Run the engine with FAF's game files, which setup installs, to get the speeds on this page. Every figure here was measured with FAF's game files, retail's runs included. A test that runs the engine on other game files, or compares it with retail running Forged Alliance's original files, measures something else, and its numbers can't be set against these.

*Snapshots: 12/12/2026, master 9c26db394 (8,000 units section); 11/12/2026, master ba0281496 (chart and first table); 10/12/2026, master bc37e42dd (second table); 09/12/2026, master 4de373f22 (third table); 07/12/2026, master b054765fa (memory traffic section); 06/12/2026, master d3df22526 (fourth table); 05/12/2026, master 7dd1131fc (fourth table); 10/11/2026, master f0e20932b (the rest).*

## 8,000 units spawned at once, 12/12/2026

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/spawn-fight-8k-dark.svg">
  <img alt="Game ticks done against real seconds from process start, for 8,000 units spawned at once and then 400 ticks of them marching and firing." src="images/spawn-fight-8k-light.svg">
</picture>

A synthetic replay on an empty 2048 map: two sides of 4,000 invulnerable land units (8 tech 1 and tech 2 types) are created in one tick, then each side attack-moves across the map for 400 ticks (40 game seconds). Both engines ran the same FAF game files (game version 3835) in the game client with the window shown, flat out, one game at a time on the same Windows PC. Master 9c26db394, x64, every switch at its default.

| | Retail | x64, one sim thread | x64, `/simworkers 4` |
|---|---|---|---|
| Process start to the first game tick seen (tick 4) | 21.3-25.8 s | 3.3-3.5 s | 3.5-6.0 s |
| Process start to tick 400 | 71.2, 83.0 s | 33.2, 33.5 s | 30.7, 36.0 s |
| Real time per tick after tick 10 | 113-137 ms | 70-74 ms | 67-74 ms |

The chart shows each engine's fastest complete run, which favours retail most (71.2 s): 2.1× retail on one thread and 2.3× with worker threads. One more retail run stopped at tick 308 without an error line and is left out. The units are created in tick 5: retail's heartbeat, which comes about once a second, reads tick 4 three times in a row there (2.2-3.3 s), ours once (under 1.2 s). Most of the gap before the first tick is loading.

## Against retail, 11/12/2026

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/speed-vs-retail-dark.svg">
  <img alt="Game seconds simulated per real second over the game, retail against our x64 on one sim thread and with 4 sim worker threads." src="images/speed-vs-retail-light.svg">
</picture>

Master ba0281496, x64, every switch at its default. The same replays, launcher and machine as the 10/12 run below; our build played each replay twice in each mode, retail once. Every run matched every recorded checksum.

| Replay | Retail | x64, one sim thread | x64, `/simworkers 4` |
|---|---|---|---|
| 26885749, 12 players, 54 min | 1803 s | 1090 s (1.65×) | 836 s (2.16×) |
| 26943656, 6 players with M28AI, 15 min | 291 s | 208 s (1.40×) | 180 s (1.62×) |

Times are from game 0:00 to the last game second. The PC was less busy than on 10/12 (retail itself played the 12-player game in 1803 s instead of 2186 s), so compare the factors, which come from runs on the same machine on the same day, not the seconds. Since 10/12 the Lua collector's sweep prefetches from the list of the last sweep's survivors, and an intel source that moves to another grid cell updates only the cells its old and new circles do not share. The AI game's factor with worker threads (1.62× against 1.65×) is within the run-to-run spread of one retail run.

## Against retail, 10/12/2026

Master bc37e42dd, x64, every switch at its default. The same method, replays and machine as the 09/12 and 06/12 runs below. Every finished run matched every recorded checksum.

| Replay | Retail | x64, one sim thread | x64, `/simworkers 4` |
|---|---|---|---|
| 26885749, 12 players, 54 min | 2186 s | 1467 s (1.49×) | 1102 s (1.98×) |
| 26943656, 6 players with M28AI, 15 min | 400 s | 298 s (1.34×) | 242 s (1.65×) |

The PC was busier than on 09/12: 20 to 36 of the 36 logical processors were busy before each game, so every game took longer than then; the factors compare runs on the same machine. Retail's second 12-player run stopped at beat 19,851 of 32,534 (the cause isn't known yet), so the 12-player retail time is its first run alone. Over the first 1,980 game seconds, which both retail runs played, x64 ran 1.60× and 1.99× as fast. Single runs (first pass, second pass): 12 players retail 2186 s (the second stopped), one sim thread 1515 s and 1419 s, 4 worker threads 1108 s and 1097 s; AI game retail 396 s and 404 s, 290 s and 307 s, 243 s and 240 s.

## Against retail, 09/12/2026

Master 4de373f22, x64, every switch at its default. The same method, replays and machine as the 06/12 run below. Every run matched every recorded checksum.

| Replay | Retail | x64, one sim thread | x64, `/simworkers 4` |
|---|---|---|---|
| 26885749, 12 players, 54 min | 1768 s | 1210 s (1.46×) | 904 s (1.96×) |
| 26943656, 6 players with M28AI, 15 min | 294 s | 236 s (1.25×) | 208 s (1.41×) |

Other work kept the PC busy through this run (13 to 28 of the 36 logical processors busy before each game, against a quieter PC on 06/12), so every game took longer than on 06/12: in the 12-player game retail 22 % longer, x64 7 % and 13 %; in the AI game retail 19 %, x64 20 % and 29 %. The load also differed between runs of one version: retail's first 12-player run started with 28 busy and took 2005 s, its second with 14 busy and 1593 s. The 12-player averages above lean in our favour for that reason; the second pass alone, where all three 12-player runs started with 13 to 18 busy, gives 1.34× and 1.88×. Single runs (first pass, second pass): 12 players retail 2005 s and 1593 s, one sim thread 1261 s and 1189 s, 4 worker threads 984 s and 849 s; AI game retail 341 s and 315 s, 260 s and 255 s, 224 s and 228 s.

## Against retail, 06/12/2026

Master d3df22526, x64, every switch at its default. The same method, replays and machine as the 05/12 run below. Every run matched every recorded checksum.

| Replay | Retail | x64, one sim thread | x64, `/simworkers 4` |
|---|---|---|---|
| 26885749, 12 players, 54 min | 1454 s | 1126 s (1.29×) | 802 s (1.81×) |
| 26943656, 6 players with M28AI, 15 min | 247 s | 196 s (1.26×) | 161 s (1.53×) |

With 4 worker threads the 12-player game runs at 1.77× to 2.00× retail's speed from minute 15 to minute 45. The two runs of one version differed by up to 14 % (retail 1579 s and 1382 s in total, load included).

The result is the same as on 05/12 within that noise. The cache-miss work of early December shows on Linux headless (4 runs each): d3df22526 plays the 12-player game 16 % faster than master of 02/12 without worker threads and 33 % faster with 4. Most of that gain was already in 7dd1131fc. The commits since then mostly skip effect updates when no camera is drawing, which never happens in the game client.

The interface's Lua heap (`gcinfo()`, logged every second in these runs) stays flat through every game: 28 MB on average and at most 38.5 MB for x64, against 45 MB and 53 MB for retail.

## Against retail, 05/12/2026

Master 7dd1131fc, x64, every switch at its default. Two vault replays, both recorded on game version 3835, played in the game client with that version's files (FAF's packages and `ForgedAlliance.exe` for 3835), flat out (`wld_RunWithTheWind 1`, `WLD_GameSpeed 50`) in a minimized 1920x1080 window, one game at a time on the same Windows PC. Each version played each replay twice, the second pass in reverse order. Every run matched every recorded checksum. Time is wall-clock seconds from game 0:00 to the end, averaged over both runs; the curves are game seconds per real second over a two-minute window of game time.

| Replay | Retail | x64, one sim thread | x64, `/simworkers 4` |
|---|---|---|---|
| 26885749, 12 players, 54 min | 1473 s | 1100 s (1.34×) | 810 s (1.82×) |
| 26943656, 6 players with M28AI, 15 min | 253 s | 191 s (1.32×) | 158 s (1.60×) |

With 4 worker threads the 12-player game runs at 1.82× to 1.93× retail's speed from minute 15 to minute 45. The two runs of one version differed by up to 10 % (retail 1571 s and 1429 s in total, load included), so each factor carries a few percent of noise.

The table below is the earlier run with 8 worker threads and the game drawing frames.

## Against retail, 10/11/2026

Five FAF vault replays, played one at a time, retail and ours back to back in the same session. Retail runs D3D9. Ours runs x64 with every switch at its default, 8 sim workers and D3D12. Time is wall-clock seconds from game 0:00 to the end of the replay. Every run matched every checksum the players recorded.

| Replay | Players | Game length | Retail | Ours | Time saved |
|---|---|---|---|---|---|
| 26919967 | 12 | 46 min | 1752 s | 964 s | **45 %** |
| 26935800 | 12 | 41 min | 1560 s | 868 s | **44 %** |
| 26928802 | 8 | 39 min | 1327 s | 834 s | **37 %** |
| 26997072 | 10 | 23 min | 236 s | 170 s | **28 %** |
| 26923388 | 2 | 45 min | 247 s | 191 s | **23 %** |

| | Time saved | Speed |
|---|---|---|
| Least (small game, both near the game's speed cap) | 23 % | 1.29× |
| Most | 45 % | 1.82× |
| Average | 35 % | 1.55× |
| All five together (5122 s → 3027 s) | 41 % | 1.69× |

The bigger the battle, the bigger the gain. In the heaviest stretch of the three large games (ticks 20,000–22,000) we take 39–50 % less time.

The first run of this benchmark, on 23/10/2026 (master f2e650e8), saved 4–33 % per replay and 24 % over all five. Our own times have come down since (868 s against 1032 s on 26935800). Retail also took 5–25 % longer in this session than on 23/10 on the same replays, for a reason not looked into, which is why both are always measured in one session.

A few more details:

- **Without sim workers** our x64 was about 9 % faster than retail (26935800, D3D9; 23/10/2026 run).
- **D3D9 is faster than D3D12 in a replay at full speed**: 924 s against 1032 s on 26935800 (23/10/2026 run).
- **Memory**: we use 0.8–1.2 GB more than retail at peak (1.3–2.3 GB against 0.6–1.1 GB private), because of 64-bit pointers and the D3D12 backend.
- **Scale**: x86 runs out of address space at about 60,000 units. x64 was still running at 90,000.
- **Multiplayer**: retail and our x64 played 30 minutes in one lobby without a desync, with and without sim workers.

## Less memory traffic, second round, 07/12/2026

Master a3d525f54 against the same engine on 2 December and master on 4 December (897d32eb0) in one race (Linux headless, each version on both processor sockets, 4 runs each, every run matching every recorded checksum):

| Replay | 2 December | 4 December | Master a3d525f54 | Faster than 2 December |
|---|---|---|---|---|
| 26885749, 12 players, one sim thread | 39.6 steps/s | 43.8 steps/s | 54.4 steps/s | +37.2 % |
| 26885749, 12 players, `/simworkers 4` | 48.5 steps/s | 60.9 steps/s | 66.6 steps/s | +37.4 % |
| 26943656, 6 players with M28AI, one sim thread | 57.7 steps/s | 60.2 steps/s | 61.5 steps/s | +6.7 % |
| 26943656, 6 players with M28AI, `/simworkers 4` | 65.7 steps/s | 67.8 steps/s | 70.4 steps/s | +7.1 % |

Other jobs shared the machine during this race, so the steps per second are lower than in the race below; each row's versions ran at the same times. On the 12-player game with one sim thread the processor's counters show 27 % fewer cycles and 46 % fewer loads that had to wait for main memory than 2 December. Recorded access by access late in that game, 128 thousand accesses per step miss a simulated 32 MB cache, against 170 thousand before this round and 587 thousand on 2 December.

This round makes the data each step writes smaller and keeps what the busy code reads in fewer cache lines:

- An entity whose mesh, underlay, sounds and intel ranges did not change, and that has no attachments, sends a 124-byte record to the screen's data instead of the 272-byte whole one (`sim_SyncEntityDelta`).
- Intel grids keep a bit per cell next to the cell counts, and the point tests read the bit, an eighth of the memory (`sim_IntelGridBits`).
- Threat maps find a blip through a flat table and skip clearing rows that are already zero (`sim_ThreatBlipIndex`, `sim_ThreatZeroCells`); decals that every army already sees leave the per-step walk (`sim_DecalSettledSkip`).
- On 64-bit, a bone's visible and interpolation flags share its first cache line, and a pose's busy fields move ahead of its bone array.

Against the master before them (b054765fa's sim code), two paired tests of the 12-player game on one sim thread gave +5.6 % and +4.7 % more steps per second, with 5 % fewer cycles and 7-8 % fewer cycles waiting for memory. Every switch is in [Switches](SWITCHES.md).

Then f869ec6bb: in the 12-player game 44 % of unit pose updates gave the pose of the step before. Aim, animation, storage and rotate controllers now test whether their update would change anything, and when all of a unit's controllers would not and the unit did not move, its pose update is skipped (`sim_PoseSteadySkip`; a pose written between steps, for example by a script hiding a bone, is always updated in full). Every pose came out identical with the switch on and off over the whole 12-player replay. Two paired tests against a3d525f54 gave +4.8 % and +1.9 % more steps per second with 1.7 % fewer instructions, and the accesses missing a simulated 32 MB cache late in that game went from 128 thousand to 110 thousand per step.

## Less memory traffic, 07/12/2026

Master b054765fa against the same engine on 2 December (Linux headless, each version on both processor sockets, 4 runs each, every run matching every recorded checksum):

| Replay | 2 December | Master b054765fa | Faster |
|---|---|---|---|
| 26885749, 12 players, one sim thread | 46.7 steps/s | 65.2 steps/s | +39.8 % |
| 26885749, 12 players, `/simworkers 4` | 54.0 steps/s | 73.6 steps/s | +36.3 % |
| 26943656, 6 players with M28AI, one sim thread | 66.1 steps/s | 73.2 steps/s | +10.8 % |
| 26943656, 6 players with M28AI, `/simworkers 4` | 73.6 steps/s | 77.6 steps/s | +5.4 % |

On the 12-player game with one sim thread the processor's own counters show 28 % fewer cycles and 55 % fewer loads that had to wait for main memory. Recorded access by access late in that game, a step now reads or writes 30.2 MB instead of 46.5 MB, and 170 thousand of its accesses miss a simulated 32 MB cache, against 587 thousand on 2 December.

The last changes of this work, on 07/12/2026, skip work whose result does not change:

- A unit or radar contact whose name, orders, weapons and attributes did not change sends a short record to the screen's data each step instead of a whole copy (`sim_SyncUnitDelta`).
- A new pose puts back to rest only the bones written since its last rest (`sim_PoseDeltaRest`).
- Units that did not move skip their intel handles until one is due (`sim_IntelSettledSkip`); radar contacts rewrite their copied flags only when they change (`sim_BlipRefreshShadow`); three hint bytes let per-step unit checks skip a cache line (`sim_HotHints`).
- Beams step on their effect records in headless and on the server too (`sim_EffectStepsBeamsLifetimeOnly`).

Against the master before them (d3df22526), two paired tests of the 12-player game on one sim thread gave +11.4 % and +12.4 % for the first four, and +6.7 % and +5.7 % for the last two on top. Every switch is in [Switches](SWITCHES.md).

## Where the speed comes from

- **Sim work on worker threads**: recon blips, entity coordinate updates, sync packets and the Lua garbage collector's mark and sweep. The collector alone went from 35.9 s to 9.3 s per game.
- **Less repeated work in the sim**: intel grids, recon blip refreshes, blueprint lookups, area queries and checksum hashing no longer redo work whose result is already known.
- **Pacing**: replays and single player compute a few beats ahead of the screen, on the original rate schedule.
- **Main thread on workers**: strategic icons, view culling, fog of war and applying each beat's unit updates.
- **Added after this snapshot, not in the table above**: unit pose updates on sim workers (`sim_ParallelPose`: 7.8 % less wall time on 26954789 in one headless off/on/on/off test, with a spread between the two off runs larger than that), and the pose, bone and economy stat shortcuts from PR #30 (4.2 % less on 28007941 on D3D9, median of 6 runs, as measured in that PR). See [Simulation bottlenecks](RESEARCH_PERF_BOTTLENECKS.md).
- **Lua and the engine calls AI scripts make** (added after this snapshot): blueprint lookups by name are remembered, the build-site deposit checks use an index, engine objects are found from Lua without temporary references, the collector and the Lua allocator ask for the next objects ahead, and on Linux the Lua heap uses 2 MB pages. On the M28AI replay 26943656 (Linux, one sim thread, two copies at once on separate cores) the original paths took 4.7-7.8 % more CPU cycles in six runs, on the 12-player replay 26885749 0.8-2.1 % in two. See `sim_BlueprintLookupCache`, `sim_DepositIndex`, `lua_FastBindings`, `lua_GcPrefetch`, `lua_ArenaPrefetch` and `lua_ArenaHugePages` in [Switches](SWITCHES.md).
- **Loading**: a `/map` or `/replay` launch starts its session during startup, the Lua interpreter dispatches through computed goto, blueprint registration does less per field, scripts are kept compiled between launches, and the map, the sim's Lua state and the sim start while the rules load. SCMP_009 with 7 AIs: about 5.1 s to 3.2 s from process start to the in-game UI.

## How many games fit on a server

Each run kept that many games going at live speed (`headless --pace`, with the server's work per player from `--view-bench`) on 8 real cores of one Xeon Gold 6144 for 60 minutes, on the Linux build of e225ad4e0. Game sizes were drawn from the replay pool's mix, and only the second half is read. 100 ms per beat is game speed 0 and 79 ms is +1. "Behind" is how much longer the games took than at exactly that speed. The last column counts places where 10 s of game ran at least one speed setting slower than the target.

| Games | ms per beat | Threads | Behind | 10 s too slow |
|---|---|---|---|---|
| 24 | 100 | one per game | 0.19 % | 0 |
| 32 | 100 | 2 workers on games of 8+ players | 0.04 % | 0 |
| 32 | 79 | one per game | 0.13 % | 0 |
| 40 | 100 | one per game | 0.83 % | 6, all after another job raised the machine's load from about 10 to 35-47 |
| 50 | 100 | one per game | 4.7 % | 21 |
| 50 | 100 | 2 workers on games of 8+ players | 10.1 % | 34 |
| 40 | 79 | one per game | 20.9 % | 67 |
| 60 | 100 | one per game | 34.1 % | 154 |

No finished game had a mismatch or crash. Games still running at the cutoff were stopped, so they have no verdict. Memory was about 230 MB per game.

So about 4 games per core holds at speed 0 and at +1. Past about 5 per core all games slow down together, small ones too, so a server has to refuse games before that point, and that isn't built yet. Nothing goes over a real network in these runs. 16 cores at 4 per core is 64 games, but no run has used 16 cores at once or any other CPU.

The heaviest games need CPUs of their own rather than a share of a core (`--cpus` in [Switches](SWITCHES.md)). These ran one game at a time at 79 ms per beat, with parallel views, on real cores of the same CPU, while other jobs used the machine at a load of about 10:

| Replay | Cores | Sim workers | Behind | Worst 30 s | Peak memory |
|---|---|---|---|---|---|
| 26978344, 8v8, 16 views | 8 | 7 | 0.44 % | 82.1 ms | 907 MB |
| 26978344, 8v8, 16 views | 4 | 3 | 5.0 % | 97.6 ms | 882 MB |
| 26885749, 12 players, 12 views | 4 | 3 | 0.10 % | 79.8 ms | 520 MB |

So 8 cores hold the heaviest game known at about +1, and 4 cores hold it at speed 0, with 95 windows of 10 s just over 100 ms near the end. All three had 0 mismatches.

## How it stays exact

The sim checksum covers every bit of game state, so a speed-up is only kept if it changes nothing:

- A step runs in parallel only when the result is provably the same as running it serially. Anything order-sensitive (Lua, random numbers, creating entities) stays on the sim thread, in the original order.
- The benchmark replay produces the same checksum on every one of its 24,565 beats with 0 and with 8 workers.
- 75 vault replays match every recorded checksum on the final build.
- Every change has a switch that brings back the original code. See [Switches](SWITCHES.md).

## What did not help

- **Lua interpreter**: about 140 CPU cycles per instruction, spent waiting on memory for table lookups. Two faster dispatch paths changed nothing, so they were dropped.
- **Running Lua callbacks in parallel**: only 2–7 % of them are independent. The rest allocate, use the random stream or call into the engine.
- **Reusing a unit's old pose object, or keeping unchanged blip lists**: in earlier trials the conditions almost never held in real games. The pose reuse later shipped as `sim_RecyclePose`, and how often it applies in a game has not been measured since. See [Simulation bottlenecks](RESEARCH_PERF_BOTTLENECKS.md).
- **Army ticks on sim workers**: a trial desynced at beat 500. Allies write into each other's resources during a tick, and platoon cleanup and AI brains run Lua. See [Simulation bottlenecks](RESEARCH_PERF_BOTTLENECKS.md).
- **Packing the spatial grid and SIMD overlap tests**: under 0.1 % change in match time, because `Sim::AdvanceCoords` is only about 3 % of a tick. See [Simulation bottlenecks](RESEARCH_PERF_BOTTLENECKS.md).

## Next

1. Pose updates still on the sim thread, such as units with aim or builder arm manipulators: about 40 % of pose updates on 26954789 when last counted (see [Simulation bottlenecks](RESEARCH_PERF_BOTTLENECKS.md)).
2. D3D12 cost in replays at full speed.
3. Memory use.
4. GPU-driven draws (branch `gpu-driven`, not merged).
