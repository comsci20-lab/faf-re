# Carried players: lab measurements

What a game gains when its slow PC doesn't simulate (issue #724), measured on 2026-12-24 in the lab: every process on one Linux machine, links over loopback. No game here went over the internet, so the figures say what the design does to game speed and to the size of the streams, not what a real connection adds.

## Summary

- **A slow PC no longer sets the game's speed.** Eight players in plain lockstep with one PC that needs 250 ms for a beat ran at 3.99 beats a second for everyone (normal speed is 10). The same players with that PC carried ran at 10.00 beats a second for everyone, with three simulating players and with two.
- **Orders.** In the slowed-down lockstep game an order showed after 1.7 s (median); with the slow PC carried, a simulating player's order showed after 0.54 s, as in a game of fast PCs, and a carried player's after 0.27 s. The carried figure is lower only because nothing here has a network delay: see "Reading the order delay".
- **Upload.** In plain lockstep each of the eight players sent 26-30 KB/s. With three simulating players each sent 4.6-5.3 KB/s to the other two, plus about 3 KB/s of views for each carried player it serves; a carried player sent 0.8 KB/s. The game here is light (commanders walking), so the view figure is a floor: [SERVER_NETWORK_MEASUREMENTS.md](SERVER_NETWORK_MEASUREMENTS.md) has what views cost in real games.
- **Every game stayed in step**: no simulating player reported a checksum mismatch, and the recording of each game played back with none.

## What ran

Eight players on Seton's Clutch, 2,400 beats (four minutes), each giving orders from the same schedules (`tools/netcompare/schedule.py`, typical profile). A simulating player is a `headless --live-match` process, a carried player a `scfa_server_probe` that gets its army's view from the simulating player that serves it and sends its orders to it. The slow PC is player 1008: its game loop sleeps 150 ms in every beat (`--live-beat-work-ms 150`), on top of the 100 ms a beat takes at normal speed. In the carried runs player 1008 is a test player like the other carried ones, with no delay added: a carried PC runs no simulation for its slowness to hold up. How a really slow PC keeps up with showing its views is not measured here.

| Run | Who simulates | Slow PC |
|---|---|---|
| lockstep, fast PCs | all eight | none (the reference) |
| lockstep, one slow PC | all eight | 1008 simulates |
| carried, three simulate | 1001-1003; 1004-1008 are carried | 1008 is carried |
| carried, two simulate | 1001, 1002; 1003-1008 are carried | 1008 is carried |

## Results

Counted from beat 300 on (30 s into the game, so the first whole view a carried player gets is not in the byte figures). A pause is a gap of more than 300 ms between two beats shown; the longest gap is the simulating players', then the carried players'. Order delay is from giving the order to the first beat shown that holds it (median of the players' medians, each player gave 187-531 orders).

| Run | Beats a second | Pauses | Longest gap | Order delay, simulating | Order delay, carried | Upload per simulating player | Carried player: down / up |
|---|---|---|---|---|---|---|---|
| lockstep, fast PCs | 10.00 | 0 | 103 ms | 546 ms | | 26.0-29.9 KB/s | |
| lockstep, one slow PC | 3.99 | 75 | 322 ms | 1,672 ms | | 10.3-12.4 KB/s | |
| carried, three simulate | 10.00 | 0 | 103 / 152 ms | 538 ms | 263 ms | 4.6-5.3 KB/s + views | 2.8-3.0 / 0.8 KB/s |
| carried, two simulate | 10.00 | 0 | 103 / 155 ms | 538 ms | 269 ms | 2.1-2.4 KB/s + views | 2.8-3.1 / 0.7-0.8 KB/s |

A carried player's views came 11-22 ms after the beat's own time at the median and 76 ms at worst. The upload column counts a simulating player's lockstep links; the views it sends are the "down" figure of each player it serves (two players each with three simulating, three each with two).

## Reading the order delay

The two order figures are not the same path, and only one of them has a fixed part:

- A simulating player shows a beat a fixed time after it was issued (`net_Lag`, 500 ms in these games), so that every other simulating player's orders for the beat have arrived by then. Its own order therefore shows after that time plus the wait for the next beat: 0.54 s here, whatever the links are, as long as they are faster than the fixed time.
- A carried player's order goes to the simulating player that serves it, which puts it into the next beat it issues; the view of a beat leaves when that player has simulated it, not when it shows it. On loopback that is at once, which gives the 0.27 s. Over real links the order's way there, the other simulating players' streams and the view's way back each add their delay.

So a carried player on a real connection should see its orders after roughly 0.27 s plus twice its delay to the simulating player plus the delay between the simulating players. That sum is not measured here.

## What this does not show

- Real connections: delay, jitter, loss and a home connection's upload limit. Issue #724 stays open for games between real PCs.
- A PC that is slow in a real way (a sim that takes long on some beats, not a fixed 150 ms on all).
- A late game: these four minutes have eight commanders and no bases, so the simulation and the views are small.
- The game's own window as a carried player. That was checked apart from these runs, with one game window carried by a simulating lab player, also when that player's process was ended mid-game; nothing was timed there. "A player's Windows PC as a simulating one" has the run.

## A player's Windows PC as a simulating one

The lab player is also a Windows program: the build target `headless_live` makes `headless_live_x64.exe` (`headless_live.exe` on x86), which is headless with the players' network and `--live-match`. It is built when asked for by name; `headless` itself stays without the game's links, as its import check wants. The game exe has the same player inside: a PC that simulates starts its own game exe a second time without a window (the measurements on this page were taken with the lab program), and every game window, that PC's own too, plays through views. With `--live-own-seat` the program serves its own player as well: the player's game window joins it with the player's own id and token, and its orders go into the program's stream as the program's own.

Checked on one Windows PC, x64, with both simulating programs bound to its LAN address:

- Two simulating programs, each ready to serve two carried players, played 1,200 beats in lockstep with no checksum mismatch.
- One game window (`/connectserver` to the first program, `/fallbackserver` to the second) was carried by the first. That program ended at beat 1,500 (`--live-quit-beat`). The window went on with the second one after 3.0 s without views, the second program took the player over at beat 1,504, and move orders the window gave after that were carried out. The second program reached beat 3,000 with no checksum mismatch.
- Two game windows, each the own player of one program (`--live-own-seat`), played 2,400 beats. Both programs ended with no checksum mismatch, and the four commands one window gave were all applied.
- The same with `--live-keep-ejected`, one window, and its program ending at beat 1,500. The other program ejected it at beat 1,505 and kept its army as a carried player's, and the window went on with that program: it stalled once, for 4.7 s, showed every later view, and the orders it gave afterwards were applied. The program reached beat 3,000 with no checksum mismatch.

`tools/netcompare/takeover_windows.py` plays the takeover of [CARRIED_PLAYERS_TAKEOVER.md](../network/CARRIED_PLAYERS_TAKEOVER.md) with this program and no test players. On a Windows server, x64: the seat was taken, the two recordings were the same file and played back with no mismatch; the pause was 12.4 s on a machine that other jobs shared.

Not built yet: the game starting this program by itself, and a lobby that picks who simulates. The programs were started by hand from a match file, as the lab does.

## Over the lobby's links

A lobby game that travels over the lobby's links ([CARRIED_PLAYERS_LOBBY.md](../network/CARRIED_PLAYERS_LOBBY.md#over-the-lobbys-links)), in three game windows on one PC: two simulating PCs, each with its program, and one carried PC. Each run is two minutes of early game, about 1,200 beats. A late view is a beat the window had to make up because its view had not come; a stall is the window waiting.

| The lobby's links | Late views in a window | Stalls in a window |
|---|---|---|
| direct, on the PC itself | 1 to 3 | none |
| every game behind FAF's Java ICE adapter 3.3.16 | 0 | none |
| a UDP relay, 40 ms latency and 5 ms jitter each way | 2 to 121 | none |
| the same relay with 0.2 % loss | 2 to 90 | up to 0.17 s in all |
| the same relay with 2 % loss | 163 to 281 | up to 0.95 s in all, the longest 0.08 s |

With the same relay and 2 % loss on the lobby's links but the game on direct links, no window had a late view. In the relay's rows the simulating PCs' own windows have late views too, so the uneven beats of the programs' lockstep over those links are part of the count; how much the link's own order adds (a lost or overtaken packet holds back the ones behind it) has not been told apart. Both simulating PCs' replays of the first two rows play back without a mismatch.

Not measured: a late game, more than one carried player on a PC, PCs in different places, and a lobby on the engine's own links.

## Running it

```bash
cmake --preset linux-clang-x64-release -DSCFA_HEADLESS_LIVE=ON
cmake --build --preset linux-clang-x64-release --target headless scfa_server_probe
export BIN=build/linux-clang-x64-release DATA=<FAF game data>
bash tools/netcompare/carried.sh runs/fast p2pfast
bash tools/netcompare/carried.sh runs/slow p2p
bash tools/netcompare/carried.sh runs/carried3 carried
SIM=2 bash tools/netcompare/carried.sh runs/carried2 carried
```

Each run prints its table (`tools/netcompare/carried_report.py <run folder>`) and plays the recording of player 1001 back to check it.
