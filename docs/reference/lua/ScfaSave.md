<!-- Made by tools/docs/lua_api.py from the source and data/lua-api.json: run its `render`, don't edit. -->

# Lua: `ScfaSave_` functions

12 functions this engine adds or changes. [All of them](../lua-added.md) · [the reference](../README.md)

## ScfaSave_Answer

```lua
ScfaSave_Answer( boolean yes )
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

This player's answer to the running save vote.

Does nothing when no vote is running or this player is not asked (`canAnswer` of `ScfaSave_State` is false).

**Arguments**

1. `boolean` **yes**: true to agree to the save, false to refuse it; one refusal ends the vote

## ScfaSave_Arm

```lua
boolean, string ScfaSave_Arm( string path, [table replacements] )
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

The next game starts from this multiplayer save.

Call it in the lobby before the game is launched: the launch then loads the save in place of starting the map. Every player's computer must arm the same save.

**Arguments**

1. `string` **path**: the save's file
2. `table` **replacements** (optional): for seats that changed hands: the saved player's name as key, the name of the player who sits there now as value

**Returns**

1. `boolean` **ok**: true when it worked
2. `string` **why**: the reason when it did not, as a sentence for the player; empty otherwise

**Example**

```lua
local path = ScfaSave_Find(saveId)
local ok, why = ScfaSave_Arm(path, { ['PlayerWhoLeft'] = 'PlayerWhoJoined' })
if not ok then
    AddChatText(why)
end
```

## ScfaSave_Armed

```lua
string ScfaSave_Armed()
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

The id of the save the next game starts from, or nil.

**Returns**

1. `string`: the armed save's id; nothing when the next game starts fresh

## ScfaSave_Available

```lua
boolean, string ScfaSave_Available()
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

Whether this multiplayer game can be saved by a vote.

True in a multiplayer game with more than one player when multiplayer saves are on in it and every player's game supports them. In a game on a server it is always true: the server decides who votes.

**Returns**

1. `boolean` **ok**: true when a save vote can be started now
2. `string` **reason**: why not, as a sentence for the player; empty when it can

**Example**

```lua
local ok, reason = ScfaSave_Available()
saveButton:SetEnabled(ok)
if not ok then
    Tooltip.AddControlTooltip(saveButton, { text = 'Save', body = reason })
end
```

## ScfaSave_Disarm

```lua
ScfaSave_Disarm()
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

The next game starts fresh.

## ScfaSave_Fetch

```lua
boolean, string ScfaSave_Fetch( string hostId, string id )
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

Gets a lobby player's copy of a multiplayer save.

Starts the copy and returns at once; `ScfaSave_FetchState` says how far it is. The file goes into this computer's save folder.

**Arguments**

1. `string` **hostId**: the lobby id of the player who has the save, usually the host
2. `string` **id**: the save's id

**Returns**

1. `boolean` **ok**: true when it worked
2. `string` **why**: the reason when it did not, as a sentence for the player; empty otherwise

## ScfaSave_FetchState

```lua
table ScfaSave_FetchState()
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

The save being fetched: phase, id, received, total, path, text.

**Returns**

1. `table`: `phase` (`'idle'`, `'fetching'`, `'done'` or `'failed'`), `id`, `received` and `total` (bytes), `path` (the file once done) and `text` (a sentence for the player)

## ScfaSave_Find

```lua
string ScfaSave_Find( string id )
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

The path of a multiplayer save with that id, or nil.

**Arguments**

1. `string` **id**: a save's id, as `ScfaSave_List` and a lobby's host give it

**Returns**

1. `string`: the save's path in this computer's save folder; nothing when it has no save with that id

## ScfaSave_Launch

```lua
table, string ScfaSave_Launch( string path )
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

A save's header with the scenario and each army's player options.

What a lobby needs to set up the game a save continues, read from the save without loading it.

**Arguments**

1. `string` **path**: a save's file, as `ScfaSave_List` gives it

**Returns**

1. `table` **info**: the save's row as in `ScfaSave_List`, with `scenario` (the scenario's table) and `armies` (each army's player options, by army number); nil when the save can't be read
2. `string` **why**: the reason when `info` is nil

## ScfaSave_List

```lua
table ScfaSave_List()
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

The multiplayer saves in the save folder: path, id, map, time, beat, players, sameBuild.

**Returns**

1. `table`: a list with one table for each save: `path`, `id`, `map`, `localPlayer`, `build`, `sameBuild` (whether this build wrote it), `time` (Unix seconds), `beat`, `gameSeconds` and `players` (a list of `{ name, ownerId, army, source }`)

**Example**

```lua
for _, save in ScfaSave_List() do
    if save.sameBuild then
        LOG(save.map .. ', ' .. math.floor(save.gameSeconds / 60) .. ' min, ' .. table.getn(save.players) .. ' players')
    end
end
```

## ScfaSave_Request

```lua
boolean, string ScfaSave_Request( [boolean rehost] )
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

Asks every active player to agree to save the game (and rehost it).

Starts the vote. Every player whose army is still in the game is asked; the game is saved on every computer at the same beat when all agree. Read the vote's progress with `ScfaSave_State`.

**Arguments**

1. `boolean` **rehost** (optional): true to save and host the game again without the players who dropped out

**Returns**

1. `boolean` **ok**: true when the vote started
2. `string` **reason**: why it did not; empty otherwise

**Example**

```lua
local ok, reason = ScfaSave_Request()
if not ok then
    UIUtil.QuickDialog(GetFrame(0), reason, '<LOC _Ok>')
end
```

## ScfaSave_State

```lua
table ScfaSave_State()
```

*Interface · since 2026.12.004 · [source](../../../src/moho/net/SessionSave.cpp)*

The save vote: phase, text, path, asker, askerIsLocal, secondsLeft, canAnswer, voters.

**Returns**

1. `table`: `phase` (`'idle'`, `'voting'`, `'saving'`, `'saved'` or `'failed'`), `text` (a sentence for the player), `path` (the save's file once saved), `asker` (name), `askerIsLocal`, `secondsLeft`, `canAnswer`, `rehost`, `voters` (a list of `{ name, answer, isLocal }`) and `dropped` (names of players who dropped out)

**Example**

A panel that follows the vote from the interface's beat function.

```lua
local function OnBeat()
    local vote = ScfaSave_State()
    if vote.phase == 'voting' then
        panel.title:SetText(vote.asker .. ' asks to save the game (' .. math.ceil(vote.secondsLeft) .. ' s)')
        panel.yes:SetHidden(not vote.canAnswer)
    elseif vote.phase == 'saved' then
        panel.title:SetText(vote.text)
    end
end
```
