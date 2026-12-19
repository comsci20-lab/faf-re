# Lobby connection test

In the multiplayer lobby, select **Lag Test** beside the connection status above the players.
In **Classic view**, it is beside **Settings**.
The host presses **Lag Test** in the results panel to start. Each row shows
a player's lowest score and the peer on that connection.

```text
Alice: 90.0% -> Carol
Bob: 100.0% -> Alice
Carol: 100.0% -> Alice
```

The score is the percentage of 240 round-trip probe replies received within
500 ms, over about one minute. Probes use the actual reliable lobby peer
connections, including their routing and retransmissions. A missing or late
reply counts against the sending player's score. Duplicate replies do not
increase it. Equal scores choose the peer name alphabetically.

Probe times include both network directions and application scheduling.
They cannot identify which peer or ISP caused a delay, measure raw packet
loss or predict simulation performance. CPU scores remain unchanged.

All participants, including observers, must run a build with this feature.
Each one's engine announces it in the lobby (`LobbyConnectionTest` in
[PEER_FEATURES.md](PEER_FEATURES.md)), and the script reads it from
`CLobby.GetPeers` (`features.LobbyConnectionTest`). The host can start once
every connected player has announced it. Players report their own outgoing
results. A detected scheduling pause longer than 200 ms makes
the run inconclusive. Shorter pauses can still affect the score.

Joining or leaving invalidates the results. Missing reports remain unknown and
are labelled after a five-second grace period. The host can start a fresh run 65 seconds
after the previous one started.

## Tests

`tests/lua/LuaLobbyConnectionTestTests.cpp` in `scfa_lua_tests` runs the
scripts in the engine's Lua 5.0, each player's lobby a copy of its own, over a
simulated network. It checks deadlines, loss, duplicate replies, shared
worst-peer results, players without the announcement, membership changes,
scheduling pauses, malformed reports and the lobby hook. CI runs it in the
Linux client job. These tests do not replace a live multi-PC lobby test.

```powershell
cmake --build --preset clang-x64-release --target scfa_lua_tests
build/clang-x64-release/tests/lua/scfa_lua_tests.exe --gtest_filter=LuaLobbyConnectionTest.*
```
