<!-- Made by tools/docs/lua_api.py from the source and data/lua-api.json: run its `render`, don't edit. -->

# Lua: `ScfaUpdate_` functions

5 functions this engine adds or changes. [All of them](../lua-added.md) · [the reference](../README.md)

## ScfaUpdate_Install

```lua
boolean, string ScfaUpdate_Install( boolean restart )
```

*Interface · since 2026.12.001 · [source](../../../src/moho/app/LauncherUpdates.cpp)*

Installs the staged release once the game ends; restart: start the game again after (quit this one).

**Arguments**

1. `boolean` **restart**: true to quit this game and start it again after the install

**Returns**

1. `boolean` **ok**: true when the install is set to run
2. `string` **why**: the reason when it is not

## ScfaUpdate_LastResult

```lua
table ScfaUpdate_LastResult()
```

*Interface · since 2026.12.001 · [source](../../../src/moho/app/LauncherUpdates.cpp)*

The last install by setup ({tag, ok, message}) once, or nil.

**Returns**

1. `table`: `tag`, `ok` and `message`, given once; nil without an install

## ScfaUpdate_Start

```lua
boolean ScfaUpdate_Start( table release )
```

*Interface · since 2026.12.001 · [source](../../../src/moho/app/LauncherUpdates.cpp)*

Downloads and checks a GitHub release for install (ScfaUpdate_State).

**Arguments**

1. `table` **release**: a GitHub release with its `assets`

**Returns**

1. `boolean`: true when the download started

## ScfaUpdate_State

```lua
table ScfaUpdate_State()
```

*Interface · since 2026.12.001 · [source](../../../src/moho/app/LauncherUpdates.cpp)*

The update download: state, step, message, key (tag), received, total.

**Returns**

1. `table`: `state`, `step`, `message`, `key` (the release's tag), `received` and `total`

## ScfaUpdate_System

```lua
table ScfaUpdate_System()
```

*Interface · since 2026.12.001 · [source](../../../src/moho/app/LauncherUpdates.cpp)*

This build's package, its folder, canInstall and why not.

**Returns**

1. `table`: this build's package, its folder, `canInstall` and why not
