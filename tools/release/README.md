# Nightly releases

The [Nightly release workflow](../../.github/workflows/nightly-release.yml) publishes master's head as the latest release when that night's [Replay parity](../parity-data/README.md) run has new desyncs in at most 5 % of the replays it played. Replay parity takes about 5 h 30 min. Its nightly schedule is off, so no nightly is published by itself now: a release is built by starting this workflow by hand (`publish` ticked, `parity_run` naming a parity run).

| Job | What it does |
|---|---|
| `plan` | The tag: the UTC year and month, the month's next number and `-nightly`, for example `2026.11.001-nightly`, a real release being the same without `-nightly`. Releases and nightlies share the numbers, which go back to 001 each month and always have at least three digits, so a number can't be read as a day. The newest release or nightly the commit descends from, for the change list. It builds nothing when that tag's release already exists, as master did not move |
| `fa-lua` | Runs [tools/fa-lua/refresh.py](../fa-lua/refresh.py) on a fresh clone of FAForever/fa, so `faf-re-lua.nx2` is made for FAF's files of that night; `build` and `build-linux` pack it from this job's files, which they keep outside `data/fa-lua` (`FAF_FA_LUA_DIR`): a replaced tracked file would make the exe `-dirty`. The summary lists what differs from the commit's `data/fa-lua`. A merge conflict leaves that file out (exit code 3); any other failure leaves the commit's data in place |
| `build` | Builds `main_x64.exe` and `main.exe` with clang-cl and zips them as a release is zipped: exe, pdb, the DXC DLLs, `fafengine\`, `faf-re-lua.nx2` (FAF interface Lua we ship until FAF releases it, [docs/SWITCHES.md](../../docs/SWITCHES.md#faf-lua-fixes-faf-re-luanx2)) and `INSTALL.txt` ([x64](INSTALL_x64.txt), [x86](INSTALL_x86.txt)). The exe reports the nightly tag as its version |
| `build-linux` | Builds the native Linux engine (`faf_client`) in an `ubuntu:22.04` container with the pinned toolchain ([tools/linux/toolchain.sh](../linux/toolchain.sh)) and packs it with [linux/package.sh](linux/package.sh): `ForgedAlliance`, the DXC libraries, `fafengine/`, `faf-re-lua.nx2`, [faf-launch](linux/faf-launch) and `INSTALL.txt` ([Linux](INSTALL_linux-x64.txt)). The package needs glibc 2.34; the step fails when anything in it needs a newer one (issue #394) |
| `check-linux` | Loads that package in the plain container images of Ubuntu 22.04 and 24.04, Debian 12, AlmaLinux 9, Fedora, Arch and openSUSE Tumbleweed ([linux/check-package.sh](linux/check-package.sh)); the release waits for it |
| `release` | Checks that every package's program reports the tag as its version, so a `-dirty` build is never signed or published ([check_version.py](check_version.py); the builds check it too, with `FAF_EXPECT_VERSION`). Writes the notes ([nightly_notes.py](nightly_notes.py)): the parity counts, every commit since the previous release or nightly, and the checksums; and `player-notes.md`, the notes for players (below). Publishes them with the zips and the two exes on their own as a full release marked as the latest, so the repository's release link and `/releases/latest` point at it |

## release.json and its signature

Every release also carries `release.json` ([release_manifest.py](release_manifest.py)): each file with its SHA-256, which file is the package for which system (`windows-x64`, `windows-x86`, `linux-x64`) and which is the setup for Windows and Linux, and the FAF game versions:

| Field | What |
|---|---|
| `faf_game_versions.tested` | the game version this release's own parity run played (the parity plan's `game_version`, from its corpus), with that run's counts under `parity` |
| `faf_game_versions.replay_checked` | the game versions this commit's replay checks cover: one per corpus in [tools/parity-data/corpus](../parity-data/corpus). The exe has the same list built in (`GetEngineInfo().TestedGameVersions`, the version resource's `FafTestedGameVersions`, the log's second line) |
| `faf_game_versions.oldest`, `latest` | the game versions whose engine patches the engine carries (`src/moho/sim/FafGameVersion.h`) |

The notes say the same in one line ("Tested on FAF game version …"). The release job signs `release.json` with the project's Ed25519 key, the repository secret `RELEASE_SIGNING_KEY` ([tools/cmd/release-sign](../cmd/release-sign)), and publishes the 64-byte signature as `release.json.sig`. The public key is [release-signing.pub.pem](release-signing.pub.pem), compiled into setup ([tools/releasesig](../releasesig)) and the game (`src/moho/app/ReleaseSigning.h`); `go test ./releasesig` checks that the three agree. Without the secret the release goes out unsigned, with a warning.

The game updates itself only from a signed release: with "Update automatically" on (the default) the launcher downloads the newest release's package and setup, checks the signature and each SHA-256, and starts that setup, which waits for the game to close, installs it with its undo, and starts the game again when the player chose Restart now (`src/moho/app/LauncherUpdates.cpp`, `data/fafengine/modules/lua/ui/launcher/updates.lua`). A development build never installs a release over itself. Setup checks a release's `release.json` too when the release has one.

[parity_gate.py](parity_gate.py) decides from the parity report: it divides the new desyncs (a `desync` verdict that the expected file doesn't list) by the replays that reached a checksum verdict (`pass`, `desync`, `expected-desync`), and cancels the release when that is more than 5 %, or when no replay reached one. Crashes, timeouts and other failures don't count. A release published with new failures says so in its notes and names them ([nightly_notes.py](nightly_notes.py)). A parity run that failed publishes nothing, and neither does a parity run started by hand, which may have played any commit or set.

## Notes for players

Every release and nightly carries `player-notes.md`: one line for each `Player-Note:` trailer of the commits since the previous one, or a line saying there are none. FAF Develop's changelog in the game's lobby shows it (issue #323), so a note says in a player's words what changed for them, and most commits have none. The trailer goes in the commit message's last paragraph, one per line:

```
feat(render): Direct3D 12 and Vulkan decode textures with DirectXTex when d3dx11_43.dll is missing (#318)

Players without the DirectX End-User Runtime of June 2010 ...

Player-Note: Direct3D 12 and Vulkan work without installing the DirectX runtime.
```

## Retries

A desync never fails a parity run: the report lists it. So a failed job in the nightly is CI's own, such as a lost runner, a timeout or a download error. The run's `retry` job then starts the [Nightly retry workflow](../../.github/workflows/nightly-retry.yml), which waits for the run to end and re-runs its failed jobs. Nightly release does the same when one of its jobs fails. A run gets three attempts at most.

GitHub starts no workflow from what the workflow token does, so a parity run that Nightly retry re-ran doesn't start Nightly release when it ends. Its `release` job starts it instead, with `publish` and `parity_run`, and only when the report passes the same gate. A re-run started by a person starts Nightly release as a first attempt does.

Started by hand, the workflow builds the commit and writes the notes as artifacts. It publishes only with `publish` ticked, and such a build has passed no parity run, as its notes say. Give `parity_run` to report a run in the notes, with any new failures named, and `note` for a line of your own, such as what was fixed after that run.

## Releases

A release is started by hand like a nightly, with `release` ticked as well: its tag is the month's next number without `-nightly` (`2026.11.014`), its title `2026.11.014 x64\Linux`. Before starting it, commit its changelog to master as `tools/release/changelog/<tag>.md`: what changed since the previous nightly or release, written for players and testers, grouped by what they notice. The notes put it on top, then the parity run, then every commit as a nightly lists them; the `plan` job stops when the file is missing. The number is counted when the run starts, so name the file after the number the next nightly would take.

Nightly tags and releases stay until someone deletes them; nothing removes old ones.

## The version a build shows

A clean build of a commit tagged `YYYY.MM.NNN` or `YYYY.MM.NNN-nightly` shows that tag in the label players see, in the lobby and on the F11 panel: `FAF-RE, Draiget & contributors, build 2026.11.001 x64`. If a commit has both, the release wins. Any other build shows the newest such number in its history and then its commit, `2026.11.007-550a314` for a build made after `2026.11.007-nightly`, with `-dirty` after it when tracked files had local edits; a build with no such tag in its history shows the commit alone. So tag a real release before building it, and pick the month's next number, counting nightlies. The older `v1.1.2` and `2026.05.11.001-nightly` tags stay as they are and are not shown this way.
