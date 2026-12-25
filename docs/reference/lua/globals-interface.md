<!-- Made by tools/docs/lua_api.py from the source and data/lua-api.json: run its `render`, don't edit. -->

# Lua: Global functions (interface)

18 functions this engine adds or changes. [All of them](../lua-added.md) · [the reference](../README.md)

## GetDisplayScale

```lua
number GetDisplayScale()
```

*Interface · since 2026.11.014 · [source](../../../src/moho/sim/UserLuaSession.cpp)*

The system's scale of the display the game window is on: 1.0 at 100 %, 1.5 at 150 %. Absent on the original executable.

**Returns**

1. `number`: 1.0 at 100 %, 1.5 at 150 %

## GetEngineInfo

```lua
table GetEngineInfo()
```

*Interface · since 2026.11.014 · [source](../../../src/moho/sim/UserLuaSession.cpp)*

The engine running the UI: Name 'faf-re', Version (release or nightly tag), Commit, TestedGameVersions (the FAF game versions its replay checks play), OldestGameVersion and LatestGameVersion (the FAF game versions whose engine patches it carries), FafClientStart (FAF's client started this game or replay). Absent on the original executable.

**Returns**

1. `table`: `Name`, `Version`, `Commit`, `TestedGameVersions`, `OldestGameVersion`, `LatestGameVersion` and `FafClientStart`

**Example**

The function does not exist on the original executable, so a mod that runs on both looks it up first.

```lua
local info = rawget(_G, 'GetEngineInfo') and GetEngineInfo()
if info then
    LOG('running on ' .. info.Name .. ' ' .. info.Version)
end
```

## GetEnvironment

```lua
table GetEnvironment()
```

*Interface · since next release · [source](../../../src/moho/render/environment/EnvironmentUserLua.cpp)*

The hour, daylight, weather, fog and exposure being drawn now, whether the map has an environment file, and what the map and the scripts ask (asked).

Describes what is drawn now: the hour, the light, the weather, and the factors on the player's fog, haze and exposure.

**Returns**

1. `table` **environment**: `hour` (the hour of the day, 12 while no day runs), `timeRuns`, `daylight` (1 in full day, 0 in full night), `night`, `weather` (`'clear'`, `'rain'`, `'snow'` or `'storm'`, after the player's option), `weatherAmount`, `fogDensity`, `haze`, `exposureGain`, `exposureKey`, `mapFile` (the map has an environment file) and `asked` (what the map and the scripts ask together, as an environment table)

**Example**

```lua
local now = GetEnvironment()
if now.night and now.weather == 'storm' then
    LOG('a stormy night, hour ' .. now.hour)
end
```

## GetReclaimZoomThreshold

```lua
number GetReclaimZoomThreshold()
```

*Interface · since next release · [source](../../../src/moho/sim/UserLuaSession.cpp)*

Camera zoom threshold below which props (trees, rocks, wrecks) can be picked for reclaim. Absent on the original executable.

**Returns**

1. `number`: camera zoom threshold below which props can be picked for reclaim (default 150)

## GetRenderFeatures

```lua
GetRenderFeatures()
```

*Interface · since 2026.12.001 · [source](../../../src/moho/render/RenderFeatures.cpp)*

The renderer features of the active graphics API, for the Options screen

## GetReplayKeyframeTicks

```lua
table GetReplayKeyframeTicks()
```

*Interface · since 2026.11.014 · [source](../../../src/moho/sim/UserLuaSession.cpp)*

The ticks with a keyframe to move back to, in order.

**Returns**

1. `table`: a list of ticks, in order

## GetReplayMomentLines

```lua
table, boolean GetReplayMomentLines( [number from] )
```

*Interface · since next release · [source](../../../src/moho/sim/UserLuaSession.cpp)*

The replay's key moments found ahead of the viewer, as lines of text, from line `from` (1 if not given) on, empty when nothing prepares the replay ahead; and whether more can come (the hidden process still runs). Absent on the original executable.

**Arguments**

1. `number` **from** (optional): the first line wanted; 1 without it

**Returns**

1. `table` **lines**: a list of strings; empty when nothing prepares the replay ahead
2. `boolean` **more**: true while more lines can still come

## GetReplayTotalTicks

```lua
number GetReplayTotalTicks()
```

*Interface · since 2026.11.014 · [source](../../../src/moho/sim/UserLuaSession.cpp)*

The replay's length in ticks; 0 when not known.

**Returns**

1. `number`: the replay's length in ticks; 0 when not known

## LoadFont

```lua
string LoadFont( string path )
```

*Interface · since 2026.11.014 · [source](../../../src/moho/ui/CMauiText.cpp)*

Load a .ttf or .otf under /mods/<mod>/fonts/ and return the family to pass to SetFont, or nil when it is refused

**Arguments**

1. `string` **path**: a `.ttf` or `.otf` file under `/mods/<mod>/fonts/`

**Returns**

1. `string`: the font's family name, to pass to `Text:SetFont`; nil when the file is refused

**Example**

```lua
local family = LoadFont('/mods/mymod/fonts/Orbitron-Bold.ttf')
if family then
    title:SetFont(family, 18)
end
```

## QueueMoveCommand

```lua
boolean QueueMoveCommand( number commandId, number targetCommandId )
```

*Interface · since 2026.11.016 · [source](../../../src/moho/ui/UserQueueReorder.cpp)*

**Arguments**

1. `number` **commandId**: the id of the queued order to move
2. `number` **targetCommandId**: the id of the order it is put before

**Returns**

1. `boolean`: true when the request was sent to the simulation

## QueueTakeFirst

```lua
boolean QueueTakeFirst( number commandId )
```

*Interface · since 2026.11.016 · [source](../../../src/moho/ui/UserQueueReorder.cpp)*

**Arguments**

1. `number` **commandId**: the id of the queued order to do first

**Returns**

1. `boolean`: true when the request was sent to the simulation

## ReplayCancelSeek

```lua
ReplayCancelSeek()
```

*Interface · since 2026.11.014 · [source](../../../src/moho/sim/UserLuaSession.cpp)*

Stops a seek where it is.

## ReplaySeek

```lua
ReplaySeek( number tick )
```

*Interface · since 2026.11.014 · [source](../../../src/moho/sim/UserLuaSession.cpp)*

Moves the replay to a tick, either way, keeping the view.

**Arguments**

1. `number` **tick**: the tick to move to; an earlier one loads a keyframe and plays forward from it

**Example**

```lua
local total = GetReplayTotalTicks()
if total > 0 then
    ReplaySeek(math.floor(total / 2))
end
```

## ReplaySeekKind

```lua
string ReplaySeekKind( number tick )
```

*Interface · since 2026.11.014 · [source](../../../src/moho/sim/UserLuaSession.cpp)*

What ReplaySeek(tick) would do now: 'load' a keyframe or 'play' forward; nil when nothing or not known yet.

**Arguments**

1. `number` **tick**: a tick of the replay

**Returns**

1. `string`: `'load'` when a keyframe would be loaded, `'play'` when the replay would play forward; nil when nothing would happen or it is not known yet

## ReplaySeekProgress

```lua
table ReplaySeekProgress()
```

*Interface · since 2026.11.014 · [source](../../../src/moho/sim/UserLuaSession.cpp)*

targetTick, currentTick, progress, restarting; nil when not seeking.

**Returns**

1. `table`: `targetTick`, `currentTick`, `progress` and `restarting`; nil when the replay is not seeking

## ResetEnvironment

```lua
ResetEnvironment()
```

*Interface · since next release · [source](../../../src/moho/render/environment/EnvironmentUserLua.cpp)*

Takes back everything SetEnvironment asked on this side.

Takes back everything the interface's scripts asked with `SetEnvironment`.

## SelectCargoUnits

```lua
SelectCargoUnits( table unitList, [boolean addToCurSel] )
```

*Interface · since 2026.11.016 · [source](../../../src/moho/sim/UserLuaUnits.cpp)*

**Arguments**

1. `table` **unitList**: the units to select, such as a transport's cargo; only living units of the player's own army are taken
2. `boolean` **addToCurSel** (optional): true to add to the selection in place of replacing it

## SetEnvironment

```lua
SetEnvironment( table environment )
```

*Interface · since next release · [source](../../../src/moho/render/environment/EnvironmentUserLua.cpp)*

Asks for a time of day, weather, fog and exposure, laid over what was asked before: { time = { cycle, hour, dayMinutes, dayShare, nightLight, nightColor, duskColor }, weather = { kind, amount, ramp, programme, loopMinutes }, fog = { density, height, color, dawn, haze }, exposure = { bias, key } }. Visual only; the player's options decide what of it shows.

Asks for a time of day, weather, fog and exposure for this player only, laid over the map's environment file, the sim's calls and what the interface's scripts asked before.

**Arguments**

1. `table` **environment**: an environment table; every section and field is optional: `time = { cycle, hour, dayMinutes, dayShare, nightLight, nightColor, duskColor }`, `weather = { kind, amount, ramp, programme, loopMinutes }`, `fog = { density, height, color, dawn, haze }`, `exposure = { bias, key }`. The fields are described in [Map environment](../../modding/MAP_ENVIRONMENT.md)

**Example**

```lua
-- A photo mode: hold the light at sunset and clear the sky.
SetEnvironment({ time = { cycle = false, hour = 19 }, weather = { kind = 'clear' } })
```
