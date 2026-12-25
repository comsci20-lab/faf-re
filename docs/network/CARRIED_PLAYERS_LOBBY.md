# Carried players in a P2P lobby

A lobby game in which only the fastest PCs simulate (#717): how the lobby chooses who simulates (#722) and how each PC starts its part of the game (#720). The game itself is described in [CARRIED_PLAYERS_TAKEOVER.md](CARRIED_PLAYERS_TAKEOVER.md) and measured in [CARRIED_PLAYERS_MEASUREMENTS.md](../measurements/CARRIED_PLAYERS_MEASUREMENTS.md).

The mode is off by default. The lobby's host turns it on with the game option **Carried Players**, or with `net_CarriedPlayers 1` for every lobby that PC hosts. A lobby with a player on another exe, or one where every PC is fast enough, plays today's P2P game.

## Terms

- A **simulating PC** runs the game's simulation, in lockstep with the other simulating PCs.
- A **carried PC** does not simulate. A simulating PC sends it what its player sees and takes its orders.
- The **simulating program** is what simulates and serves the players on a simulating PC. On Windows it is the game's own exe, which the game starts a second time without a window (`--live-match`): no other program is needed. On Linux and macOS the game has no such part yet; there it is the lab program `headless_live`, which a build with `SCFA_HEADLESS_LIVE` makes. The game window itself only shows the game, on every PC.

## Why the game runs twice

A game window shows one player's army: the simulation's scripts read which army has the focus, effects are left out for armies the focus doesn't see, and unit poses are reduced to what that army needs. A simulation that serves several players' views has no focus army. So a simulating PC's game starts its own exe a second time, without a window or a graphics device, to simulate. Its game window joins that the same way a carried PC's window joins it. When the simulating program ends, its player goes on through another simulating PC.

The simulation on threads of the window's own process is the next step (#720). Nothing in the engine limits a process to one world, and a window that shows views makes no simulation of its own. What the two would share has to be separated first: the effects' settings and step lists, the save and rejoin state, the loader, and the hooks a window sets for its own simulation.

## What the lobby does

1. Every game that can play the mode says so in its lobby announcement (`CarriedPlayers`, [PEER_FEATURES.md](../modding/PEER_FEATURES.md)). Once a link to another player is up, it tells that player its **offer**: its speed, its upload (`net_CarryUploadKbps`), the port its simulating program would serve at (`net_CarryPort`), whether it can simulate (a Windows game can; a Linux or macOS game can't yet), and whether its lobby links run through a relay on its own PC. The speed is the game time the PC simulates per real time at the heaviest step of its speed probe (1000 = real time); `net_CarrySimSpeed` sets it by hand, and a PC the probe never ran on counts as fast enough. A game tells its offer again when it changes, for example when its probe ends while it is in the lobby.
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

- A simulating program ends (a crash, or its PC is too slow and the others put it out): its player and the players it carried go on through another simulating PC.
- A simulating PC's game closes or crashes: its program ends with the game's process, and the other simulating PCs go on as when a player quits a P2P game.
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

`/simulate <match file>` starts a simulating PC's part without a lobby, for tests: the game starts the simulating program with that match and joins it. See [SWITCHES.md](../reference/SWITCHES.md) for the switches that go with it.

## Limits

- With direct links a carried PC reaches its simulating PC by UDP at the address the lobby has for that player, and the simulating programs link each other with ICE links of their own that have no server list, so they need a path between their PCs' own addresses. A relay that isn't on the player's own PC and shows another address is not recognised: there a carried PC asks its simulating PC for five minutes and then leaves the game. `net_CarryTunnel 2` on the host sends such a lobby's game over its links too.
- Observers: a game with observers plays as plain P2P.
- A carried player can't take over a seat (#725) in a game started from a lobby yet: the lobby hands out no seat keys.
- A Windows x64 game simulates with its own exe, so an installed game can simulate. An x86 game is carried: it has the simulating part inside (`/simulateprogram` can name it), but no game was played yet with a 32-bit simulating copy among 64-bit ones, so it doesn't offer to simulate. Linux and macOS games are carried, never simulating: their game has no simulating part, and no package holds the lab program.
- A game that the launcher records as a stream (`/savereplay gpgnet://...`) has not been played in this mode: the simulating program is given the stream's address, and nothing has checked that the launcher takes it.
