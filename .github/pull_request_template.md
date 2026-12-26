## What changed

<!-- What the PR does and why. Link the issue it closes. -->

## Evidence

<!-- Required: a CI check fails the PR when this section is empty. For each change, what shows the problem and what shows the change fixes it, so a reviewer can check it without testing everything again: a replay ID and the beat it goes wrong at, log lines, a crash stack, before/after screenshots or a video for UI and rendering, the test that covers it. "Should work" or "not built" is not evidence: a PR that was not built and run is closed without review. -->

## Sim impact

<!-- The most important part of the review. Tick exactly one. A replay plays back bit for bit like retail only if the sim does exactly what the original ForgedAlliance.exe did, so anything that can change sim state is checked against replays (docs/development/RETAIL_REPLAY_PARITY.md). If you are not sure, tick the last box and say why. -->

- [ ] **None.** UI, rendering, audio, movies, tooling, docs or build only; nothing the sim reads or writes.
- [ ] **Replay or network only.** Replay reading/writing, playback controls, lobby, connections; the sim gets the same commands on the same beats.
- [ ] **Sim code touched, behaviour should stay identical.** Refactor, crash fix, or a performance change behind a switch.
- [ ] **Sim behaviour changes on purpose.** Gameplay fix, ported FA-Binary-Patches change, new Lua sim function. Say below how it is gated.
- [ ] **Not sure.**

<!-- Code under src/moho/sim, unit, ai, entity, command, collision, path, projectile, vision, script, math, src/lua, src/legacy/math and the containers folders runs in the sim, and so does the sim Lua under data/scfa. A CI check fails the PR if it ticks "None" and changes files there; tick "Not sure" if you think the change is still safe. -->

**If the sim behaviour changes:** <!-- Game version it is gated on (sim_FafGameVersion), or the switch that turns it off, and what retail replays do with it. A change that is always on breaks every retail replay and every multiplayer game against a retail client. -->

**If it is a performance change:** <!-- Switch name (console variable and startup flag), its row in docs/reference/SWITCHES.md, and confirmation that both settings give the same checksums. -->

## Build

- Arch: both <!-- every PR that changes code or build files is built on x64 and x86, and its change tried in the game -->
- Compiler and config: <!-- e.g. clang-cl Release via build.ps1 -Arch both -->

## Testing

<!-- Replays are only for a PR that touches sim code, shared containers included; otherwise leave the table empty. Such a PR plays the whole core set from docs/development/PR_REPLAY_CHECK.md on x64 AND on x86 (a CI check fails it with fewer than 3 different replays on either; the extended set too for pathfinding, formations, x87 math, AI-facing engine functions or sim threading). One row per replay and arch; list every replay you played, including the ones that failed. -->

| Replay ID | Arch | `sim_Workers` | Renderer | Result |
|---|---|---|---|---|
| | x64 | | | <!-- all checksums match / first mismatch at beat N / crash --> |
| | x86 | | | |

- [ ] Played in a live lobby (which clients: ours, retail, both)
- [ ] Checked in game by hand (what you looked at)

## Notes for the reviewer

<!-- Anything you could not test, known side effects, follow-ups. -->
