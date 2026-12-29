# Starting the game from FAF's Java client (legacy GPGNet launch)

FAF's Java client starts the original game with `/gpgnet 127.0.0.1:<port>`: the game connects to that port, and the client's ICE adapter runs the lobby over that socket (GPGNet) and carries every peer link through local UDP ports. This engine takes that way of starting again, for any featured mod, so the unchanged FAF client can run it. It is the first stage of [FAF_CLIENT_INTEGRATION.md](FAF_CLIENT_INTEGRATION.md).

In this mode the game's own network ([LAUNCHER_NATIVE_NETWORK.md](LAUNCHER_NATIVE_NETWORK.md)) is off: the adapter, not the engine, decides how fast and how reliably the game's packets travel. The game says so in the lobby (see [The notice](#the-notice)).

## Who may start the game this way

The startup check (`src/moho/app/OutsideLaunch.h`) takes a `/gpgnet` start for any featured mod and from any build of ours: an official release, a test build, or one built locally. The start has to run through the adapter only, so not with `/scfahandoff` (a launcher takes one way or the other), `/nativenet`, `/rejoin` or `/connectserver`. Otherwise it shows the reason and the game ends.

A build says in its version resource what the wrapper below hands to it: `ScfaLegacyGpgNet` lists the featured mods (`faf,fafbeta,fafdevelop`), and `FafOldestGameVersion` and `FafGameVersion` are the oldest and newest FAF game versions it plays. The engine itself takes any featured mod. `ScfaOutsideLaunch` stays `handoff-signed`, as clients compare that value whole.

## Getting FAF's client to start this engine

On Windows x64, setup does it: it asks "Play with this engine from FAF's own client too", and `--faf-client` does it without asking. FAF's client has to have been started once, and has to be closed while setup changes its settings, as it writes them again when it closes.

By hand: in FAF's client, Settings, Forged Alliance, set **Command Line Format for Executable** to the line below, with the folder the engine is in. The client replaces `%s` with the path of its own `ForgedAlliance.exe` and adds the game's arguments. A percent sign in the folder's name is written twice.

```
"C:\ProgramData\FAForever\bin_x64\scfa-faf-wrap.exe" %s
```

To undo it, clear the setting, or run setup with `--no-faf-client`. `--uninstall` clears it too. Clear it before deleting the engine's folder by hand, or the client can't start any game. Setup never changes a command of the player's own in that setting: it says so and shows the line above.

### Why a wrapper

Before each game FAF's client copies the featured mod's files into its `bin` folder, `ForgedAlliance.exe` included, replacing any file that differs from FAF's list, and then writes the game version into that exe. An exe of ours put in its place is gone at the next game, and the version stamp would break it. So the engine stays in its own folder, and `scfa-faf-wrap.exe` beside it (`tools/setup/FafWrap.h`) picks the exe for each start.

### Which exe a start gets

The engine gets a game or a replay (a file or a live stream) when both hold:

- The featured mod is one that the engine's version resource lists. The wrapper tells it from the command line's `/init` file.
- The game version the client got ready (`GameVersion` in its `fa_path.lua`) is one the engine plays. An engine without FAF's newest exe patches would go out of step with the other players, so after a FAF update FAF's exe plays until an engine release takes the new version, as with this engine's own launcher. FAF's exe also plays replays from before the engine's oldest version.

Everything else starts FAF's exe with the arguments unchanged, also when there is no engine beside the wrapper or it is a release that lists other mods.

The engine gets the same arguments, with the init file by its full path. Either game keeps the working folder the client gave the wrapper. The wrapper waits for the game and exits with its code. The client stopping the wrapper stops the game.

Each start is one line in `scfa-faf-wrap.log` beside the wrapper, with the reason, and without the player's country and clan and without the replay's file or address. `SCFA_FAF_WRAP_ENGINE` names another engine exe, for testing.

## Inside the game

- `/gpgnet` is answered by `CFG_GetArgOption` only after the startup check allowed it (`CFG_SetLegacyGpgNetAllowed`), so FAF's lobby script sees it through `HasCommandLineArg` as in the original game.
- Startup (`src/moho/app/CScApp.cpp`, `StartLegacyGpgNetFromCommandLine`) attaches the launcher link to the adapter's socket (`LAUNCHLINK_AttachSocket`) and starts FAF's `/lua/multiplayer/gpgnet.lua` screen.
- The link (`src/moho/net/LauncherLink.cpp`) connects and reads on a thread of its own, and writes each of the game's commands whole under a lock of its own. The framing is GPGNet's (`NET_EncodeSocketCommand`, `NET_ReadSocketCommand` in `src/moho/net/Common.cpp`): the name's length and bytes, the argument count, then each argument's type byte and value, little-endian.
- The adapter's commands go to the lobby as in the original game: `CreateLobby`, `HostGame`, `JoinGame` and `ConnectToPeer` with the adapter's local addresses, and so on. Native-mode handling (`NATIVENET_HandleCommand`) stays off, as the game wasn't started with `/nativenet`.
- The adapter closing the socket queues `ConnectionShutdown`; a read error queues `CommunicationError`. Both are logged with `GPGNET:`.
- The live replay goes to the client's replay server through `/savereplay gpgnet://...`, unchanged.

## The notice

The engine sets the Lua global `ScfaLegacyAdapterLink` for this start. The lobby hooks then show `/scfa/modules/lua/ui/lobby/legacy_notice.lua`. The hooks are `data/scfa/lua/ui/lobby/lobby.lua` for custom games and `data/scfa/lua/ui/lobby/autolobby/autolobbycontroller.lua` for the matchmaker. The notice is a panel at the top of the screen saying that the game connects through the FAF client's ICE adapter, not the engine's own network, and that connection speed and game performance aren't guaranteed in this mode. It closes after 15 seconds, or at once with its **X**, and shows once per game start.

## Limits

- Co-op, Nomads and the other featured mods start FAF's exe (`ScfaLegacyGpgNet` decides).
- Setup changes FAF's client on Windows x64 only. On Linux the same setting usually holds the command that starts Wine.
- FAF's client looks for the game's window under the program it started, which is the wrapper. So its "game is full" notice shows, but doesn't flash the game's taskbar button or bring the window to the front, with either exe.
- The client's option to run the game with FAF's debugger attaches that to the wrapper and not to the game. The engine writes crash reports of its own.
- The setting belongs to one Windows account. Setup sets and clears it for the account that runs it: another account that uses the same engine folder clears it by hand before the engine is removed.
- Only FAF's Java client. FAF's Rust client has no part in setup.
- No return to a match after a crash (`/rejoin`).
- The game's own network, its network panel and tray icon aren't used; the adapter's own window and tray icon are FAF's.
- Peer links are the adapter's: their latency, relays and reconnects are as good as the adapter in use (FAF's Java adapter today).

## Testing

- `tests/online/UpdateRulesTests.cpp`: who may start the game this way.
- `tests/startup/StartupArgsTests.cpp`: `/gpgnet` is answered only once the startup check allowed it.
- `tests/net/TcpStreamTests.cpp`: GPGNet's framing byte for byte, both directions over a real socket, and a clean close told from one inside a command.
- `tests/setup/FafWrapTests.cpp`: the wrapper's choice of exe and arguments, games and replays, and the program itself.
- `tests/setup/FafClientTests.cpp`: the client's setting changed and put back by setup.
- The multiplayer rig plays it with FAF's own adapter: `tools/scenarios/2p-legacy-jar.yaml`, the original exe and a test build of ours, each behind a `faf-ice-adapter.jar`.
