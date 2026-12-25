<!-- Made by tools/docs/lua_api.py from the source and data/lua-api.json: run its `render`, don't edit. -->

# Lua: UserUnit

2 functions this engine adds or changes. [All of them](../lua-added.md) · [the reference](../README.md)

## UserUnit:ClearSelectionBracketPositionOverride

```lua
UserUnit:ClearSelectionBracketPositionOverride()
```

*Interface · since 2026.11.016 · [source](../../../src/moho/unit/core/UserUnitLua.cpp)*

Clear selection bracket center position override

## UserUnit:SetSelectionBracketPositionOverride

```lua
UserUnit:SetSelectionBracketPositionOverride( Vector position )
```

*Interface · since 2026.11.016 · [source](../../../src/moho/unit/core/UserUnitLua.cpp)*

Override selection bracket center position

Draws the unit's selection bracket round another point than the unit's own centre, until `ClearSelectionBracketPositionOverride` is called.

**Arguments**

1. `Vector` **position**: the bracket's new centre, a point on the map
