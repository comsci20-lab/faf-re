# Client-server games

In a server game one machine runs the only simulation and every player's game shows what that server sends ([the dedicated server plan](../README.md), `src/server`, `src/remote`). A lockstep game runs the whole simulation on every player's machine and waits for the slowest. This page covers three parts of server games: where the games are listed (the master server), who may host them, and how a player's own units feel responsive although the simulation runs elsewhere.

## The master server

The control service (`tools/cmd/control-service`, [CONTROL_SERVICE.md](CONTROL_SERVICE.md)) is the master server. It runs on our Kubernetes cluster at `scfare-master.draiget.dev` (the older name `c2s-scfa.draiget.dev` stays for games already released). It is never in a game's path: it lists hosts and games, signs players in with their FAF account, places lobbies and passes requests on.

Two kinds of host appear in its list:

| Kind | What runs the game | How it gets listed |
|---|---|---|
| Dedicated host | `server-host` on a server machine, one `server` process per lobby | in the service's configuration, or registered by its operator with an operator key and renewed every heartbeat ([CONTROL_SERVICE.md](CONTROL_SERVICE.md) "Registration") |
| Player-hosted game | a player's own game starts the `server` program next to itself and joins it like any other player | listed by that player's game under `/api/v1/games` with the player's FAF sign-in, renewed every heartbeat |

An entry that misses three heartbeats is dropped, so a host that crashed or lost its network leaves the list 45 to 53 seconds after its last heartbeat at the default heartbeat of 15 seconds (the service checks every half heartbeat).

A player-hosted game runs the whole simulation on the host player's machine, so that player could in principle read what the fog of war hides. Tournaments and rated games therefore stay on dedicated hosts; player-hosted games are for ordinary lobbies, where they replace lockstep's wait for the slowest player with one machine's pace.

### Hosting on your own PC

In the launcher's Create game window, "On my PC" (shown when a master server answers and the game was built with server mode) hosts a game this way (`src/online/HostedGame.cpp`, `FafOnline_HostServerGame`):

1. The game writes a match file into its data folder (`hosted/match.lua`): the host in seat 1 with a host's powers in the lobby (`MatchLobbyControl = 'player'`), one open seat per other player, each with its own random token.
2. It asks the router to forward UDP port 27300 to this PC (`src/online/PortMapping.cpp`, on libplum: PCP, which includes NAT-PMP, then UPnP-IGD), and starts `server_x64.exe` (`server` on Linux) from its own folder as a child process, on the game files it has loaded, listening on UDP port 27300 over IPv4 and IPv6. The server's output goes to `hosted/server.out`. Closing the game ends the server.
3. Before the first listing it waits up to 10 seconds for the router's answer and asks two public STUN servers (Google's and Cloudflare's) which outside address this PC's datagrams leave from (`src/online/HostReach.cpp`). It lists the game on the master server with the open seats' join lines and the join code, if one was given, at the address the STUN servers agree on and the outside port the router forwards. When neither is known the address is sent as `:27300` and the master fills in the address the listing came from. The address and port stay as first listed, since claimed seats are matched by their join line.
4. Once the server's log says its lobby is open, the game joins it over `127.0.0.1` like any other player.

Other players see the game in the launcher's games list and join it there: their game claims a seat from the master (with the code, if the game has one) and connects with the join line it gets. The listing is renewed every 5 seconds while the lobby waits and every heartbeat once the game runs, and is taken off when the server ends.

The host's router has to let UDP port 27300 through to the host's PC. The game asks it to (`net_PortMapping`); a router with UPnP or NAT-PMP turned off needs a port forward made by hand. While the game server starts, the launcher's footer says what the check found (`FafOnline_HostedGame().reach`, `reachCause` and `reachPort`, worded in the player's language), and the log has an `ONLINE: hosted game:` line for each answer:

| `reach` | What it means |
|---|---|
| `open` | the router forwards the port, or the PC has a public address itself (a firewall on the PC can still block players: nothing outside sends to the port to check) |
| `closed` | the router didn't open the port itself; a forward made by hand still works, and the line says so |
| `behind` | the router forwards it, but its outside address is a private one (another router in front), a carrier-grade NAT one (the 100.64/10 range, shared between the provider's customers) or not the one the STUN servers see: a forward on the home router doesn't help; the line points to a game on our servers |
| `unknown` | nothing answered |

The host's game joins its server once this is known, and stays 5 seconds longer on a warning so it can be read. A router that takes only permanent UPnP leases gets one; the game removes it when hosting ends, but a game that crashes leaves it on the router until the router restarts or the port is mapped again. A game behind a carrier-grade NAT can't be hosted this way; issue #802 tracks hole punching for that case.

## Own units on the client

A server-mode client runs no simulation. A view of beat `B` leaves the server, crosses the network, and waits in the view buffer (`src/remote/client/InterpBuffer.h`), which keeps the display a few beats behind the newest view so a late view doesn't freeze the picture. An order goes to the server and is applied at a later beat. Without prediction, a click moves a unit only after the round trip, the server's beat, the unit's own start (a commander turns on the spot first) and the buffer's depth (measured below: 0.7 s on a LAN, 1 s at 100 ms each way).

`net_ClientPredict` (on by default) shows the player's own units where the server will have them when an order given now takes effect, as Source-engine games do with the local player. Everything else, enemies and allies included, stays on the display's beat.

### The model

- The **lead** `K` is the view buffer's depth, plus how far past the newest view a command sent now goes in, plus how many beats the unit takes to act on it. The server answers every command with the beat it applied it at (`CommandAnswer`); the client keeps the last 32 answers and uses their median. Before any answer it assumes 3 beats.
- The sim starts a move a few beats after the order goes in (a path search, the steering's first turn). The client measures that **reaction** for every predicted order, from the beat the order went in to the first view where the unit's step or facing changes (by a fifth of a full-speed step or 10 degrees), and uses the median of the last 9; before any is measured it assumes 2 beats. A predicted move starts that many beats after its order's beat, so the move shows at the click and the server's own start matches it.
- Each own unit is shown at beat `D + K`, where `D` is the display's beat:
  - up to the newest view `N`, from the server's data, which is exact;
  - past `N`, carried on from the unit's state at `N`. While the data holds an order but doesn't show the unit acting on it yet (at most 10 beats), the prediction runs from the unit's state just before the order's beat instead, so a unit that was already walking turns at once and isn't carried straight on until the server's turn arrives. A move order the data doesn't hold yet steers the unit towards its target with its blueprint's `MaxSpeed`, `MaxAcceleration`, `MaxBrake` and `TurnRate`; a unit moves while it turns, slowing when the target lies behind it, and brakes to stop at the target. Without such an order the unit keeps the last beat's motion and stops at the target of its last order.
  - Issue #795: the server sends each player the routes its own land units' navigators follow (the twelfth lane of a view, `src/remote/wire/PathLane.h`): the corners of the route from the point the unit steers at, at most 16, sent when they change. A unit keeping its place in a formation gets none: that place moves with the formation every few beats, so it would go again each time, and the unit doesn't stop there; it is carried on as before. Past `N`, a unit whose order the data holds, with a route the server sent after that order went in, or a unit no order of this client's moves, steers from corner to corner with its blueprint's motion and brakes by the distance left along the route, instead of carrying on or steering straight at the order's point through what stands in the way. It does so while the data shows it following the route (heading within 45 degrees of the route's next corner, turning towards it, or getting going): a unit the server moves some other way, as a fast unit circling in a group or one pushed in a crowd, is carried on by its own motion (`SPredictConfig::routeWhileFollowed`); measured with the server probe's `--predict-variants` on the same games, on three games of a 17-unit group it lowered or kept the 95th-percentile error (1.62 to 1.51, 1.18 and 0.87 to 0.85 world units) and lowered the mean in one (0.429 to 0.413), keeping it in the others, with the worst error up to 0.14 higher; a single commander's turn and quick re-orders were unchanged. The rule doesn't judge a unit before the data shows it acting on its order, while it gets going, or just past a corner whose next leg bends away, and a unit it finds off the route is carried on, never sent back to the guessed route or straight at the order's point. A move order the data doesn't hold yet goes by a route the client guesses when the order is given (`src/remote/client/PredictRoute.h`): a search on the map's cells round the blocking terrain, slopes and water the map has and the structures the client holds, from the unit's place to its point (straight when nothing is in the way, to the nearest reachable cell when the point is shut in, and on for the point when the search, at most 4000 cells, runs out first); a structure takes the layers of its footprint at the cells the sim marks for it (its blueprint's occupy rects, or else its footprint), and a unit's test is the sim's (the ground's caps at its origin cell, less the layers taken there); the server's route for the order replaces it once it comes. Structures the client doesn't see (under the fog) and other units are not in the guess.
- Moves are the orders a click gives: `Move`, `FormMove`, `AggressiveMove` and `FormAggressiveMove` to a ground point, replacing the queue. Queued orders (shift-click), attacks, builds and the rest are not predicted; their units still lead and show the server's motion as it comes.
- A group keeps its shape around the click: each unit's goal is the target plus its offset from the group's middle, pulled in to a radius of 2.5 units times the square root of the group's size. The server's formation then corrects the details.
- Land units stand on the terrain the client holds; other units keep the height in the data.
- The body goes with them. A unit's mesh is drawn from its pose's bones, placed by the pose's own world transform, so each led unit gets copies of its poses placed where it is shown, and the bones of the beat it is shown at when the view buffer already holds that view (else of the newest view that has the unit). Its walk animation runs on the led beat as far as the data goes, and whatever sits on its bones (build and weapon beams, muzzles) starts from where it is drawn. In a game through 100 ms of lag each way, 98 % of the poses shown came from a view ahead of the display.
- The legs go with them. A led unit stands at a place the data reaches beats later, so its bones can still stand while it walks on the screen, or still walk after it stopped. The sim plays a walking unit's `Display.AnimationWalk` at `AnimationWalkRate` times its speed over `MaxSpeed`, so the clip's time is the distance walked times `AnimationWalkRate / MaxSpeed`. The client keeps that time for the screen from the led steps and for the data from the views whose bones it shows. When the two differ, it moves the clip on the pose's bones: the clip starts with the unit's first led step and stops with its last. Once the data walks too, the screen's legs run at no less than half and no more than one and a half times their pace until the two times agree, so they never jump; then the data's bones show as they are. Units with an idle animation (`Display.AnimationIdle`) and units without a walk clip are left to the data.

### Corrections

New knowledge changes where a unit should stand: a view showing the order went in a beat later than guessed, a path around a cliff, a unit blocked by another. Each display tick the client works out again where the unit should have been on the previous tick; the difference from what it showed becomes an offset that fades with a time constant of `net_ClientPredictSmoothMs` (150 ms by default). The unit therefore never jumps; it slows down or catches up for a moment. A correction that lengthens the drawn step adds at most half of the unit's own step. A unit on its way, whose order's point is still a few steps off and whose server data still shows it going the way it was drawn going, slows on screen to no less than half of the last tick's step. A new order makes the server slow a walking unit for a few beats, and the prediction, running ahead of the newest view, carries that change of pace on; without this the unit stopped dead or stepped back on screen. A change of the lead is handled the same way. Issue #795: on the move the drawn facing turns towards the drawn step at no more than the unit's turn rate, and while the prediction moves the unit the drawn step points no further off that facing than 10 degrees, or than the prediction's own step points off its own facing (a hover unit drifting, a unit pushed in a crowd). A new view can turn the drawn path faster than the unit turns, and the unit then slid sideways while its facing caught up; the part of the step it may not draw yet stays in the offset and is drawn once it faces that way. A unit the prediction holds still and a step that goes back past the unit's side are drawn as before: holding those left units turning on the spot, far from where the server had them. The offset holds back at most a second of the unit's full-speed travel; the rest of the step is drawn as it comes. A correction longer than 12 world units (a teleport, a unit dropped from a transport) is applied at once.

A refused or dropped order removes its prediction, and the unit eases back to where the server keeps it.

### What isn't led

Air units (their turns don't follow the ground model), structures, units without speed, units attached to something (loaded in a transport) and units being built are shown on the display's beat with everything else. A unit at rest looks the same at `D` and at `D + K`, so leading it costs nothing.

Effects are made and ticked when their view arrives, which is about the buffer's depth before that view's beat is displayed. The effects that follow a led own unit (its hover, exhaust and engine glow, lights, beams from it) read the unit where the screen will draw it when that view's beat is shown (the view's beat plus the lead shown, with the correction the unit is drawn with), its bones placed on that transform, not the server's place `K` beats behind; the predictor takes each view's own units before its effects tick for this. The game log's `hosted effects` line counts these reads (`own units where drawn`). Projectiles are shown on the display's beat, so a moving own unit is up to `K` beats ahead of where the server fires its shots (at 3 world units per second and a lead of 5 beats, 1.5 units). An own shot new while own units are led therefore takes the lead of the led own unit nearest to where it appeared (within 12 units: the one that fired it) and loses it over `net_ClientPredictShotsMs` (300 ms by default): it leaves the muzzle drawn and is on its real path, and at its real target, from then on. Other players' shots stay as the data has them.

### Switches and counters

| Switch | Default | Does |
|---|---|---|
| `net_ClientPredict` | 1 | 0 shows own units with everything else |
| `net_ClientPredictMaxLead` | 8 | the most beats own units are shown ahead |
| `net_ClientPredictSmoothMs` | 150 | how long a correction takes to fade; 0 applies it at once |
| `net_ClientPredictPoses` | 1 | 0 leaves own units' bodies and animation on the display's beat (only their position leads) |
| `net_ClientPredictWalk` | 1 | 0 leaves led units' legs as the data's bones have them (needs `net_ClientPredictPoses` 1) |
| `net_ClientPredictShotsMs` | 300 | how long an own shot's start at its led unit fades; 0 shows shots where the server has them |
| `net_ClientPredictTrace` | 0 | an own unit's entity id: its prediction is logged every display tick (`PREDLOG`), for diagnosis |

Every 600 views the game log has a line `server driver: own units: ...` with the moves predicted, the lead, the reaction (beats, and how many orders measured it), how many places were shown ahead and past the newest view, the corrections (count, mean and largest length), how many snapped, and how many poses were placed with the led units (and of them, with the bones of a view ahead of the display), how many of those had their walk clip moved (and of those, while the data's bones still stood), how many own shots started at a led unit, how many routes came from the server, and the guessed routes by result (straight, round something, to the nearest reachable cell, boxed in, cut short) and the time they took. The server's `views so far` line has the bytes of the path lanes.

### Measured

`tools/server-probe --predict <csv>` runs the same predictor on what a probe player receives, under a display that stands two beats behind the newest view (three on the lossy link) and ticks once a beat, and writes the ordered unit's places. A server played a one-player match against an AI; the probe ordered its commander 8 world units east, then west, every 8 seconds, 18 orders per run, through the probe's own bad network (`--latency-ms` each way, `--jitter-ms`, `--loss`):

| Network | Order to visible motion, without | with prediction | Shown place against the server's at its beat (median, worst) | Largest step a tick, without / with |
|---|---|---|---|---|
| LAN | 687 ms | 186 ms | 0.015, 0.080 units | 0.18 / 0.20 units |
| 50 ms each way, 10 ms jitter | 815 ms | 115 ms | 0.021, 0.167 units | 0.18 / 0.23 units |
| 100 ms each way, 20 ms jitter, 2 % loss | 1045 ms | 146 ms | 0.025, 0.721 units | 0.51 / 0.81 units |

Medians of the 17 orders each run could time. "With" is bounded by the display's tick: the first tick after the click already shows the unit setting off. No correction snapped; the largest, 1.04 units, came on the lossy link. The commander moves about 0.16 units a beat (the median step without prediction), so a median error of 0.02 units is an eighth of a beat's motion.

The model and its corrections are tested without the engine in `tests/remote/OwnUnitPredictorTests.cpp` (`scfa_own_unit_predictor_tests`): a click moves the unit on its own tick and the server's data takes over without a jump; an order applied later and slower than guessed eases onto the server's track; a refused order puts the unit back; a change of lead doesn't jump; a teleport snaps; a catch-up tick holds; air units are left alone; turn rate, stopping at the target and the pairing of answers with commands.
