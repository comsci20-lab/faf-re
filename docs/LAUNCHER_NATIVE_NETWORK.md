# The game's own network (native mode)

Issue #274. The game runs every peer link itself: ICE over libjuice, a link that FAF's Java ICE adapter accepts as one of its own, and WebRTC between two of our builds. No ICE adapter runs beside it.

In native mode a FAF client doesn't run the game's lobby or relay its messages: it hands the game the player's sign-in and the game to play, and the game signs in to FAF's lobby server and does the rest ([LAUNCHER_HANDOFF.md](LAUNCHER_HANDOFF.md), which also says who may start the game that way). The in-game launcher's own matches run the same way. The lobby server needs no change.

## The lobby server's messages for the game

Inside the game, FAF's lobby connection and the game's launcher link pass these to each other in memory (`src/online/GameLink.h`, `moho::LAUNCHLINK_AttachInProcess`). The names are FAF's lobby server's.

1. **On the game's `GameState Idle`** the game's lobby connection gives its link:
   - `IceServers [json]`: the TURN/STUN list for this game, as a JSON text: a list of `{urls, username, credential}` (`urls` may be a list or a single string, `url` works too), or the API's ICE session object with the list under `servers`. URLs may be `turn:host:port` or `turn://host:port`, with `?transport=udp|tcp`.
   - `CreateLobby [init mode, port, login, id, 1]`: init mode 1 for matchmaker games, else 0; the port may be 0.
2. **Every lobby-server message with `"target": "game"`**, with its arguments as the server sends them:

   | Message | Arguments | What the game does |
   |---|---|---|
   | `HostGame` | map | a new game session |
   | `JoinGame` | login, id | a new game session; a link to the host as answerer |
   | `ConnectToPeer` | login, id, offer | a link to that player, offerer when `offer` is 1 |
   | `DisconnectFromPeer` | id | closes the link |
   | `IceMsg` | sender id, text | that player's signalling, for its link |

   The link has no booleans: `offer` goes as an int (0 or 1).
3. **Every game message goes to the lobby server**, the game's signalling `IceMsg [receiver id, text]` included. The server routes it: `GameConnection.handle_ice_message` sends it to the receiver's game as `IceMsg [sender id, text]` (FAF's server `server/gameconnection.py:465-485`).

Link states are in the game log (`NETLINK: peer …`).

## When the game crashes in a match

The game can come back to its match (issue #275), with `/rejoinoffer /rejoinkeyfile <file> /con net_PeerFeatures=1;net_RejoinAccept=1`. Each game writes a new seat key to that file as it begins (`CPeerFeatures::Announce`), and a game restarted with `/rejoin` reads it back to prove its seat; only the public half goes to the other players. The game offers a return (`RejoinOffer`) only when every player's engine announced it can take one. With these on, a player who drops and never comes back is ejected as in the original game.

Returning needs whoever holds the player's lobby connection to remember the game's `JoinGame` and `ConnectToPeer` and replay them to the returning game, since the server sends them once. That was the FAF client's GPGNet listener; with the handoff the game holds the connection itself and dies with it. A handed-over game therefore can't come back after its own crash yet; the other players still wait for it as in the original game, and play on without it.

## Telling our exe from the original

In FAF both files are `ForgedAlliance.exe`, and the x86 build is 32-bit like the original, so a launcher reads the exe's version resource (issue #314, `src/moho/app/MohoVersion.rc`):

| Field | Our exe | The original |
|---|---|---|
| `ProductName` | `scfa-re` | `Supreme Commander Forged Alliance` |
| `ProductVersion`, `FileVersion` | the release tag, for example `2026.11.001` or `2026.11.001-nightly`; any other build has its commit, for example `7104a74` | `1, 5, 0, 1` |
| numeric file version | `2026.11.1.0` for that tag; `0.0.0.0` for other builds | `1.5.0.1` |
| `FafGameVersion` | the FAF game version the build is made for: the newest one whose engine patches it carries, for example `3841`. The engine reads the game version it plays from the game data's `/lua/version.lua`, so nothing patches the exe. Game data newer than this needs engine patches the build lacks: the game logs that it may desync and the in-game launcher shows a notice, so a client should not start this build for it | absent |
| `FafTestedGameVersions` | the FAF game versions the build's replay parity checks play, ascending and comma-separated, for example `3835,3840` | absent |

A launcher checks `ProductName` only, under the string table `040904b0`. On Windows it is `VerQueryValue` with `\StringFileInfo\040904b0\ProductName` (JNA's `Version` in Java). A launcher that also runs on Linux, where the game runs under Wine, reads it from the file's resource section instead.

## Game command line

| Option | Meaning |
|---|---|
| `/nativenet` | native mode (the console variable `net_NativeNet 1` does the same) |
| `/nativenetrelay` | only TURN-relayed candidates: the client's "force relay" setting, or the API session's `forceRelay` |
| `/nativenetbind <address>` | ICE host candidates use this local address. Optional; for machines that drop loopback UDP to sockets bound to every interface |

`net_NativeNetWebRtc` (default 0; 1 enables it) offers a WebRTC data channel to peers that are our builds too (#239). A channel opens only when both sides offer it. It stays off because raw ICE with the lane came out ahead in the comparison posted on PR #277. `net_NativeNetRedundancy` (default 2) carries game datagrams to those peers on the redundant lane, each repeated up to that many times until acked (#240). `net_NativeNetEncrypt` (default 1; 0 turns it off) encrypts that lane with peers that offer it too, with keys agreed per connection from public keys in the ICE ufrag (#289, [NETBRIDGE.md](NETBRIDGE.md#lane-encryption-289)). A Java adapter peer keeps the plain ICE link; an older build of ours gets the lane unencrypted. `net_GameChannel` (default 1) offers the game channel: with a peer that offers it too, each connection carries its stream on a net channel instead of the lane, encrypted with the same keys ([NETWORK_MEASUREMENTS.md](NETWORK_MEASUREMENTS.md)). Its ufrag mark, `s+`, is unknown to builds from before it, so between such a build and this one the lane stays on and neither end encrypts it.

## Inside the game

`src/moho/net/NetlinkPeers.cpp` (`NATIVENET_*`), on the game's own peer links (#233):

- `CGpgNetInterface::PullTask` passes each launcher message to `NATIVENET_HandleCommand` first.
  - `IceServers` and `IceMsg` are taken there.
  - The server's `JoinGame [login, id]` and `ConnectToPeer [login, id, offer]` start the link. They are then rewritten to the shipped form `[address, login, id]` with the peer's engine address (`240.x.y.z:p`, `src/netlink/EngineLinks.h`), so the lobby script runs unchanged.
  - `DisconnectFromPeer` closes the link; `HostGame` and `JoinGame` start a new session.
- `CreateLobby` gives the game its own player id for the links.
- Signalling from a link goes out as `IceMsg [receiver id, text]`.
- When the game sends `GameEnded`, links stop restarting.

## Network panel

With no adapter there is no adapter window, so the game shows its links itself and lets the player act on them (#322): `net_ShowPanel 1`, or Ctrl+Shift+F11 in the game window (F11 alone stays FAF's connectivity screen). The renderer draws it in the same pass as the debug overlays (`src/moho/app/NetworkPanel.cpp`), so it shows in the lobby, on the loading screen and in a game, over Direct3D 11, 12 and Vulkan. Mouse presses on the panel go to the panel, with the release that ends them; the game never sees them, and moves still reach it. Its text is Consolas from Windows' fonts folder, drawn from an MSDF atlas like the interface's text; without that file it is Courier New through GDI.

Along the top: **Copy diagnostics** (the build, every link with its counts, the log file's path and the network log lines), **Log folder**, and **X** to close. Three tabs:

- **Peers**: one row per peer.

  | Column | From |
  |---|---|
  | state | the link's state (`LinkStateName`); `#n` after the n-th connection attempt |
  | path | `direct` or `relayed`, then the selected pair's candidate types, local/remote (`host`, `srflx`, `prflx`, `relay`) |
  | round trip | the offerer's echo; on the answerer, which sends no echo, the lane's smoothed RTT, or the game channel's on a link that runs it; on neither, the median of the last nine round trips the game's own packets show (each names the serial it answers, as the game's ping reads it) |
  | loss, resends, copies | the game protocol's own counts on this link (`src/netlink/GameCounters.h`, as faf-netbridge's statistics lines): serial numbers that never arrived, DATA packets the game sent again because no acknowledgement came in time, and DATA packets sent twice on purpose while the link has resent lately (`net_DuplicateGapMs`). On a link with jitter the resends include packets that were only late, and each one turns the copies on for 10 s, so both counts can climb with nothing lost |
  | lane | `encrypted`, `plain` or `off` (#240, #289) |
  | picked | the path picked for this link: `auto`, `relay only`, `relay via host:port` or `no relay` |

  A click on a row selects the peer. Under the table: **Reconnect** (as the link is), **Auto**, **Relay only**, **No relay**, and **Relay via** one button per TURN server. Each reconnects the link on that path and keeps it for the link's later attempts. Unlike FAF's Java adapter, Auto keeps direct candidates and TURN on every attempt. When this client controls ICE and a working relay has a higher-priority direct check pending, it can send over the relay while allowing up to five seconds from the first such selection for a direct route to win. It can settle earlier when the checks finish. A peer controlling ICE sets its own timing. Auto leaves an established connection up until it fails or the player requests a change. With `/nativenetrelay` the game takes relayed candidates only, and No relay is greyed out.
- **Log**: the game log file's path and the last 200 `NETLINK:` and `NET:` lines, 18 at a time; the mouse wheel and **Older** / **Newer** scroll, **Copy log** copies them.
- **ICE servers**: the TURN and STUN servers new links use (from `IceServers`), with **Every peer through this relay** per TURN server, and Auto, Relay only or No relay for every peer at once.

**Log folder** opens Explorer with the log file selected (`SHOpenFolderAndSelectItems`). When the shell refuses, for example for a game run as another Windows user than the desktop's, the log file's path goes on the clipboard and the panel says so.

Both ends filter candidates according to the chosen path. The pick travels with the candidates as a `fafPath` field (`auto`, `relay` or `norelay`) in the `IceMsg` JSON, sent only to a peer whose ufrag carries our prefix, since the Java adapter rejects unknown fields. A compatible peer on Auto follows it for that attempt. Older builds of ours ignore the field.


## Tray icon

With no adapter there is no adapter tray icon either, so the game shows one while it runs its own links (#321, `src/moho/app/NetworkTray.cpp`, switch `net_TrayIcon`). It comes with the first link setup (native mode), or with the first launcher notice that arrives while another app is in front (a Windows notification needs the icon), and goes when the launcher link shuts down or the game exits. Its tooltip counts links up, relayed and lost. A click opens its menu:

- one line per peer: state, path and round trip, as on the panel;
- **Network panel**: shows or hides the panel, as Ctrl+Shift+F11 does;
- **Reconnect**: drops the link to one peer and connects again. The offerer offers again at once; when the answerer asks, the offerer notices within 10 s, when its echo goes unanswered. Auto still tries direct routes on reconnect.
- **Open log folder**: Explorer with the game's `/log` file selected; when the shell refuses, the path goes on the clipboard and a notification says so;
- **Copy diagnostics**: the build, every link with its counts, the log file's path and the latest network log lines, for a bug report.

The icon has its own thread and window, so the menu works while the game window is minimised after alt-tab.

## Change points in the launcher

[LAUNCHER_HANDOFF.md](LAUNCHER_HANDOFF.md#what-the-client-does) is the whole contract. For downlords-faf-client (FAForever/downlords-faf-client#3599): when the exe is ours and its version resource says `handoff-signed`, check its signed `release.json` before the launch, sign out of the lobby server, serve the handoff on 127.0.0.1, start the exe with `/scfahandoff`, show the states, and sign in again when it quits. No ICE adapter, no GPGNet listener and no message relay for our exe; the original exe keeps the adapter.

## Testing

`tests/online/LauncherHandoffTests.cpp` plays a client's side of the handoff. Peer links are covered by `tests/net` and by the multiplayer rig (`tools/seat`, mpemu), which drives test builds.
