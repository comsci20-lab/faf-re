# Carried players in a P2P lobby

A lobby game in which only the fastest PCs simulate (#717): how the lobby chooses who simulates (#722) and how each PC starts its part of the game (#720). The game itself is described in [CARRIED_PLAYERS_TAKEOVER.md](CARRIED_PLAYERS_TAKEOVER.md) and measured in [CARRIED_PLAYERS_MEASUREMENTS.md](../measurements/CARRIED_PLAYERS_MEASUREMENTS.md).

The mode is off by default. The lobby's host turns it on with the game option **Carried Players**, or with `net_CarriedPlayers 1` for every lobby that PC hosts. In a matchmaker game the match's own options turn it on ([below](#in-a-matchmaker-game)). A lobby with a player on another exe, or one where every PC is fast enough, plays today's P2P game.

## Terms

- A **simulating PC** runs the game's simulation, in lockstep with the other simulating PCs.
- A **carried PC** does not simulate. A simulating PC sends it what its player sees and takes its orders.
- The **simulating program** is what simulates and serves the players on a simulating PC. On Windows, Linux and macOS it is the game's own exe, which the game starts a second time without a window (`--live-match`): no other program is needed. A Linux, macOS or 32-bit Windows game offers to be such a PC only with `net_CarrySimulateOwnExe 1` (see Limits). An Android app starts no programs, so a game there never simulates. With `net_CarryInProcess 1` it is no second program but threads of the game's own process (below); what this page says of the simulating program holds for them as far as it has been played ([Known limits](#known-limits)). The game window itself only shows the game, on every PC.

## Why the game runs twice

A game window shows one player's army: the simulation's scripts read which army has the focus, effects are left out for armies the focus doesn't see, and unit poses are reduced to what that army needs. A simulation that serves several players' views has no focus army. So a simulating PC's game starts its own exe a second time, without a window or a graphics device, to simulate. Its game window joins that the same way a carried PC's window joins it. When the simulating program ends, its player goes on through another simulating PC.

### In the game's own process

`net_CarryInProcess 1`, or the start switch `/simulateinprocess`, runs the simulating program's work on threads of the game's own process instead (#720). It is off by default and works on 64-bit Windows only. It is the same player with the same options: the game makes the program's arguments and reads them itself (`src/headless/LiveOptions.h`), and one thread runs what the program's main thread runs (`src/headless/SimulateInGame.cpp`). The window still shows only views. It joins the simulation at the loopback address, as it joins the program.

A window that shows views makes no simulation of its own, so the process still holds one. What the two would share is separated:

- **Effects.** The simulation's effects only run out their lifetime, and the window's are drawn. Each has its own list of loaded effects, and the step lists are the simulation's alone.
- **Saves and rejoin.** Votes and keyframes are the simulation's. The window has no part in them, and its own client manager leaves them alone when it closes.
- **Links.** The simulation's links belong to its own game port. The lobby's links keep theirs under the same player addresses.
- **Loading.** The simulation loads the map with a loader of its own, after any map the lobby is still loading ahead. Neither load prepares the simulation's scripts early, so the simulation makes its own.
- **Scripts.** The simulation's scripts see no window session: no replay flag, no cursor position, no focus to move.
- **The game's version and fixes** are set once, by the simulation. The window plays the same game and doesn't set them again.
- **Hooks.** The renderer's hook for a new simulation is off while it runs, and its water splashes, speed records and desync reports don't mix with the window's.

These stay different from a second program:

- A crash in the simulation ends the game too, so its player doesn't go on through another simulating PC. The players it carried do.
- The simulation runs with the console settings of the game. A second program is given only the game's `/init`.
- The simulation keeps the model geometry and the scripts' copy of the blueprints, which a second program leaves out, so it needs more memory than that program does.
- At the end of the game the window waits until the simulation has been taken down.
- Its lines are in the game's own log (`SIMULATE:` and `LIVE:`), not in a file of their own.

When the simulation can't run in the process, the log says why and the game starts the second program. A Linux, macOS or 32-bit Windows game always does that: two games in one process have been played on 64-bit Windows only. The next game with carried players simulates in the process again, after the last one's simulation has ended. A game that isn't this one (a replay, a single-player game) ends a simulation that still runs before it begins.

### Known limits

- **Put out of the game.** Not yet played: the simulation on the game's threads is put out mid-game (it is too slow, the others outvote its checksums, or its link is down) while its window plays on.
- **Saves and seats.** Not yet played: a save vote, a rejoin or a seat takeover while the simulation runs on the game's threads.
- **Long games.** The longest game played this way took 22 minutes. The figures here come from that one game, with three players on one PC, drawn at half the resolution with the lowest graphics settings. Memory (private bytes) in minute 5 and in minute 20: the game that simulated on its own threads 1453 and 1812 MB; the game that had started the second program 1008 and 1278 MB, and the program itself 364 and 503 MB; the carried player's game 979 and 1257 MB. The players had about 900 units in all by minute 21. In a second game of 22 minutes, at the full resolution, nobody built more than a few units, and the memory stayed level from the start: 1429, 1020 and 345, and 1020 MB. No longer game has been played. Late in such a game, a frame that takes in a view is shown later in its turn: at 30 frames a second, 95% of the frames after minute 8 came within 57 to 59 ms of the one before, against 37 ms in lockstep.
- **Cheats.** With cheats on in the lobby, a game with carried players still refuses the commands that create, move and destroy units and props or step the game. It refuses them from every player, the simulating PCs' own included, with both ways of simulating.
- **The window.** Not yet played: a window that is minimised or stops answering while the simulation runs in its process.
- **Matchmaker games.** Not yet played: such a game with FAF's live replay stream (`/savereplay gpgnet://...`). Not yet checked: that each player's game result reaches FAF from it.
- **Linux and macOS.** Such a game offers to simulate with its own exe only with `net_CarrySimulateOwnExe 1`, and it has not been played with a carried player. The macOS game builds with it.

## What the lobby does

1. Every game that can play the mode says so in its lobby announcement (`CarriedPlayers`, [PEER_FEATURES.md](../modding/PEER_FEATURES.md)). Once a link to another player is up, it tells that player its **offer**: its speed, its upload (`net_CarryUploadKbps`), the port its simulating program would serve at (`net_CarryPort`), whether it can simulate (`net_CarrySimulateOwnExe`: by default a 64-bit Windows game says it can, a Linux, macOS or 32-bit Windows game that it can't; an Android game never can), and whether its lobby links run through a relay on its own PC. The speed is the game time the PC simulates per real time at the heaviest step of its speed probe (1000 = real time); `net_CarrySimSpeed` sets it by hand, and a PC the probe never ran on counts as fast enough. A game tells its offer again when it changes, for example when its probe ends while it is in the lobby.
2. The host's game makes a **plan** whenever a player comes, goes or changes its offer (`MakeCarryPlan`, `src/moho/net/CarryPlan.h`, over `ChooseCarryPlan`): the PCs fast enough simulate, at least two of them, and each other player goes to the simulating PC with the most upload left. A PC that can't simulate never does. When any player's game says that its links run through a relay, the game travels over the lobby's links (below). With `net_CarryTunnel 0` on the host the plan is a plain P2P game there. The plan holds a random token for each player's seat.
3. The host's game sends the plan to every player. A simulating PC is told every token, because its program lets any of the game's players in; a carried PC is told only its own. The lobby's chat says who simulates and who is carried when that changes, and the sim speed column shows it for each player (below).
4. At launch every game holds the same game config and the same plan. A game whose config has observers, or whose human players are not the plan's, plays a plain P2P game; every game comes to that answer from the same data.

The plan message comes before the host's launch on the same link, so a player's game always launches by the plan the host's game launched by.

## What the lobby shows

- **The option.** Carried Players (Off, On) is a game option of the lobby, with the other options of the game. Only the host's choice counts: the host's game passes it to the engine, and the engine makes the plan. Off is the default.
- **The chat.** One line whenever the plan changes: who simulates and who is carried by whom, or that every PC simulates again. When the host turns the mode on and the game stays as any other, the line says why (every PC is fast enough, a player's game can't play the mode, too few players).
- **The sim speed column.** In FAF's lobby screen a simulating player's speed is green and a carried player's cell says `carried`. In this engine's own lobby screen a carried player's cell says `carried`. A carried PC's speed doesn't count for the game's speed, so the word stands in its place.
- **The column's tip.** It says the player's part: `Simulates the game and carries <names>`, or that the player is carried and by whom. While the mode is on and nobody is carried, it says why every PC simulates.
- **Where it does nothing.** In a lobby on a game server, where the server simulates, and in a lobby that restores a save, the mode stays off whatever the option says. A game server's own list of settings doesn't have the option.

For the lobby's script (`data/scfa/lua/ui/lobby/lobby.lua` uses all three):

| Name | What |
|---|---|
| `CLobby:SetCarriedPlayers(on)` | The host's choice for this lobby. Other players' games ignore it. The game option's key is `ScfaCarriedPlayers` (`Off`, `On`) |
| `CLobby:GetCarryPlan()` | The last plan: `on` (the host turned the mode on), `active` (some players are carried), `text` (the chat's line), `reason`, `overLinks`, and `players` by player id: `{ simulates = true, carries = { ids } }` or `{ carriedBy = id }`. `players` is empty while every PC simulates |
| `CarryPlanChanged(self)` | Called on the lobby object, when it has such a function, each time the plan changes |

### In a matchmaker game

A matchmaker game has no player who sets options, so its queue turns the mode on: it lists the game option `ScfaCarriedPlayers` with the value `On` among the match's game options. No queue sends it today, so matchmaker games play as before. FAF's client and this engine's launcher pass every game option of the match to the game (`/gameoptions ScfaCarriedPlayers:On`), and FAF's automatic lobby keeps one it doesn't know as it is given.

The option of the game that hosts the match holds for every player. The plan is made as in any lobby, so a match with a player on another exe, or where every PC is fast enough, plays today's P2P game, and the log says why. Every player's connection screen says under the connection grid who simulates and who is carried by whom, or why every PC simulates. The match starts five seconds after every player is ready, so the line is there before the start.

The automatic lobby doesn't measure a PC's speed. The plan takes the speed the PC has stored, which the launcher's menu or a custom lobby measured. A PC that has none stored counts as fast enough, so it is not carried, however slow it is.

## What each PC does at launch

A simulating PC's game:

1. writes the match file for its program: the lobby's game config with its keys in a fixed order (`LuaSourceText`), the lobby's seed, the carried players and the tokens;
2. starts the simulating program with that match, to serve at `net_CarryPort`;
3. keeps its lobby links to the other simulating PCs and carries the programs' link offers over them, so the programs link to each other the way the lobby's players were linked; an offer that arrives while this game is still in its lobby is kept for its launch;
4. joins its own program as its player once the program says that it serves.

A carried PC's game joins the simulating PC the plan gave it, at that PC's address as the lobby knows it and the port from the plan. It asks again every second until that PC's program serves.

The simulating program writes the game's replay where the game would have written it: to `/savereplay`'s target when the game was started with one, otherwise as the profile's last game. It is an ordinary lockstep replay. A carried PC's game writes none.

Every game also knows a second simulating PC and goes on with it when its own has been silent for `net_ServerFallbackSeconds`.

A simulating program says that it is ready for the first beat once its own game and the players it carries have loaded, or after 180 seconds. The lockstep game starts when every simulating program is ready, so the first beat waits for every player as a P2P game does.

## When something ends

- A simulating program ends (a crash, or its PC is too slow and the others put it out): its player and the players it carried go on through another simulating PC. With `net_CarryInProcess 1` a crash ends the player's game as well.
- A simulating PC's game closes or crashes: its program ends with the game's process. The game stands for about 10 seconds, until the other simulating PCs put the lost one out (`--live-eject-seconds`, which every game sets to 10 for its simulating program). Then it goes on as when a player quits a P2P game, and the players the lost PC carried go on through another simulating PC. An order given in that gap can be lost.
- A simulating PC's player leaves the game for the menu, also while it loads: that PC's part ends too, and the players it carried go on through another simulating PC after a short gap (`net_ServerFallbackSeconds`, 3 by default).
- A simulating PC's game window is minimised or stops answering: its program goes on simulating, so the other players notice nothing. A minimised window keeps taking its views and is up to date when it is shown again.
- A carried PC's game closes or stays silent for 30 seconds (`--live-carried-gone-seconds`): its army is ended, as a P2P player's is.

## Over the lobby's links

A relay on the player's own PC (a launcher's ICE adapter) gives the other players an address at `127.x`, and the engine's own links give each a made-up one, so no PC knows another's address. A game that sees either says so in its offer, and the plan then says that the game travels over the lobby's links (`net_CarryTunnel`, 1 by default; issue #720). Every game's offer also says whether it can play that way; with one that can't (a game of ours from before this), a lobby on relayed links plays a plain P2P game, as it did before. A relay that gives the players another address than these is not seen: there the host sets `net_CarryTunnel 2`, which uses the lobby's links in every lobby.

In such a game:

- Every PC keeps the lobby links its part of the game uses: a simulating PC those to the other simulating PCs and to every carried PC, a carried PC those to the PC that carries it and to the one it would go on with.
- Each game holds a tunnel (`src/remote/net/CarryTunnel.h`). A simulating PC's program is started with `--live-tunnel` and writes its lockstep datagrams for the other programs to a UDP socket of its own game, which sends each over the lobby link to that player's game, where the tunnel hands it to the program there. No ICE link of the programs' own is made.
- A carried PC's game joins a UDP socket of its own tunnel instead of the simulating PC's address. The datagrams cross the lobby link, and the simulating PC's tunnel gives them to its program's seat port from one local socket for each carried player, so the program sees each at an address of its own; the answers go back the same way.
- While such a game runs the links may send 4 MB a second each (`net_MaxSendRate` and `net_MaxBacklog` are raised and put back at the end). A link that holds more than 512 KB unsent loses the tunnel's datagrams until it has caught up; the lockstep and seat channels resend what they need. The log says once a minute how many datagrams were sent, taken, dropped and held back.

A game reads and writes these links on a thread of their own about every millisecond, so a datagram doesn't wait for the game's frame. The lobby link is reliable and in order, so a lost packet holds the ones behind it until it is sent again. [CARRIED_PLAYERS_MEASUREMENTS.md](../measurements/CARRIED_PLAYERS_MEASUREMENTS.md#over-the-lobbys-links) has what was measured: no late views behind FAF's ICE adapter on one PC, and from a few to a fifth of the views late on links with latency and loss.

When a simulating PC's program ends, the games that played through it go on with their second host over the same links: each game's tunnel holds a second socket for that PC from the start.

## From the command line

`/simulate <match file>` starts a simulating PC's part without a lobby, for tests: the game starts the simulating program with that match and joins it. See [SWITCHES.md](../reference/SWITCHES.md) for the switches that go with it. `/simulateinprocess` beside it runs that part on threads of the game.

## Limits

- With direct links a carried PC reaches its simulating PC by UDP at the address the lobby has for that player, and the simulating programs link each other with ICE links of their own that have no server list, so they need a path between their PCs' own addresses. A relay that isn't on the player's own PC and shows another address is not recognised: there a carried PC asks its simulating PC for five minutes and then leaves the game. `net_CarryTunnel 2` on the host sends such a lobby's game over its links too.
- Observers: a game with observers plays as plain P2P.
- A carried player can't take over a seat (#725) in a game started from a lobby yet: the lobby hands out no seat keys.
- A Windows x64 game simulates with its own exe, so an installed game can simulate. Linux, macOS and Windows x86 games have the simulating part inside too, but no game with carried players has been played with such a PC simulating, so they don't offer it and are carried. `net_CarrySimulateOwnExe 1` makes a game offer it, for that test. An Android game is carried, never simulating, because an app starts no programs.
- A game that the launcher records as a stream (`/savereplay gpgnet://...`) has not been played in this mode: the simulating program is given the stream's address, and nothing has checked that the launcher takes it.
