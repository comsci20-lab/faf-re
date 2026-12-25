<!-- Made by tools/docs/lua_api.py from the source and data/lua-api.json: run its `render`, don't edit. -->

# Lua: `ScfaLogs_` functions

1 function this engine adds or changes. [All of them](../lua-added.md) · [the reference](../README.md)

## ScfaLogs_Share

```lua
boolean, string ScfaLogs_Share()
```

*Interface · since 2026.12.004 · [source](../../../src/moho/app/NetworkTray.cpp)*

The game's logs to the system's share sheet (Android), for a bug report.

**Returns**

1. `boolean` **ok**: true when the share sheet opened
2. `string` **why**: the reason when it did not; nil otherwise
