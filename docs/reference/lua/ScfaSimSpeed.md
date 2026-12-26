<!-- Made by tools/docs/lua_api.py from the source and data/lua-api.json: run its `render`, don't edit. -->

# Lua: `ScfaSimSpeed_` functions

3 functions this engine adds or changes. [All of them](../lua-added.md) · [the reference](../README.md)

## ScfaSimSpeed_Busy

```lua
boolean ScfaSimSpeed_Busy()
```

*Interface · since 2026.12.005 · [source](../../../src/headless/SimProbeLua.cpp)*

A sim-speed prediction is being made; ask ScfaSimSpeed_Predict again when it is done.

**Returns**

1. `boolean`: true while a prediction is being made

## ScfaSimSpeed_NoteGame

```lua
ScfaSimSpeed_NoteGame( table game )
```

*Interface · since 2026.12.005 · [source](../../../src/headless/SimProbeLua.cpp)*

The game now starting (players, ai, mapSize, map, simMods), so its end refines this PC's curve.

**Arguments**

1. `table` **game**: `players`, `ai`, `mapSize`, `map` (the map's file) and `simMods` (how many active mods change the sim) of the game that starts

## ScfaSimSpeed_Predict

```lua
table ScfaSimSpeed_Predict( table game )
```

*Interface · since 2026.12.005 · [source](../../../src/headless/SimProbeLua.cpp)*

The sim speed the players' probe curves predict for a game (count, curves, players, ai, mapSize, requested, lag), from similar reference games; nil without them.

**Arguments**

1. `table` **game**: `count`, `curves`, `players`, `ai`, `mapSize`, `requested` and `lag`

**Returns**

1. `table`: the prediction; nil without reference games
