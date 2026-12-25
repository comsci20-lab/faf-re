<!-- Made by tools/docs/switches.py from docs/reference/SWITCHES.md: run its `render`, don't edit. -->

# Switches: replays and saves

Each switch with the first sentence of its row. The whole row, with its measurements and the reason for its default, is in [SWITCHES.md](SWITCHES.md) (search for the name) and in [data/switches.json](data/switches.json). [All areas](switches-by-area.md).

| Switch | What it does |
|---|---|
| `replay_KeyframeEvery` | The replay viewer: ticks between the keyframes it keeps to move back to (300 is 30 seconds of game time), more when saves get slow, so that saving takes at most 5% of normal playback<br><sub>Default: 300 · At start: `/con`, and Options > Gameplay > Replay keyframe spacing · Applies: live; the hidden copy (`replay_PrepareKeyframes`) takes it when a replay opens</sub> |
| `replay_KeyframeMaxMB` | Disk space one replay's keyframes may take, compressed with zstd<br><sub>Default: 2048 · At start: `/con`, and Options > Gameplay > Replay keyframe cache · Applies: live</sub> |
| `replay_KeyframeQuietDisk` | The replay viewer's keyframes on a weak PC or a slow disk: the hidden process stays below normal priority, which the game's init file would otherwise raise to high, and compresses each keyframe as it saves it, on a ...<br><sub>Default: 1 · At start: `/con` · Applies: live; the hidden process takes it when a replay opens</sub> |
| `replay_PrepareKeyframes` | A hidden copy of the game's exe (`/replaykeyframes`, no window or device), below normal priority, writes a replay's keyframes ahead of the viewer into the same folder, so a first jump forward can load one and the ...<br><sub>Default: 1 · At start: `/con`, and Options > Gameplay > Replay background preparation · Applies: when a replay opens; off also stops a running one, keeping what it wrote</sub> |
| `save_FastKeyframeArchive` | headless: a replay keyframe's save looks up tracked pointers in a hash index instead of a tree and writes through a memory buffer instead of one `fwrite` per value, in the same file format<br><sub>Default: 1 · At start: `/con` · Applies: live (next keyframe)</sub> |
