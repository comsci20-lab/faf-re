<!-- Made by tools/docs/lua_api.py from the source and data/lua-api.json: run its `render`, don't edit. -->

# Lua: CLobby

2 functions this engine adds or changes. [All of them](../lua-added.md) · [the reference](../README.md)

## CLobby:GetCarryPlan

```lua
table CLobby:GetCarryPlan()
```

*Interface · since next release · [source](../../../src/moho/net/MatchLobbyCarry.cpp)*

Who simulates and who is carried in the game this lobby would launch.

The lobby host's last plan for a game with carried players ([CARRIED_PLAYERS_LOBBY.md](../../network/CARRIED_PLAYERS_LOBBY.md)). The engine calls the lobby object's `CarryPlanChanged(self)`, when it has one, each time the plan changes.

**Returns**

1. `table`: `on` (the host turned the mode on), `active` (some players are carried), `text` (the line the lobby's chat got), `reason` (why the plan is what it is), `overLinks` (the game travels over the lobby's links) and `players`, by player id as a string: `{ simulates = true, carries = { ids } }` for a simulating player, `{ carriedBy = id }` for a carried one. `players` is empty while every PC simulates

**Example**

```lua
local plan = lobbyComm:GetCarryPlan()
local mine = plan.players[lobbyComm:GetLocalPlayerID()]
if mine and mine.carriedBy then
    LOG('carried by player ' .. mine.carriedBy)
end
```

## CLobby:SetCarriedPlayers

```lua
CLobby:SetCarriedPlayers( boolean on )
```

*Interface · since next release · [source](../../../src/moho/net/MatchLobbyCarry.cpp)*

The lobby host's choice of a game in which only the fastest PCs simulate.

Turns the mode on or off for this lobby, as the game option Carried Players does. Only the host's game makes the plan: in another player's game the call changes nothing. `net_CarriedPlayers 1` on the host turns the mode on whatever this says.

**Arguments**

1. `boolean` **on**: true: the fastest PCs simulate when a player's PC would slow the game down
