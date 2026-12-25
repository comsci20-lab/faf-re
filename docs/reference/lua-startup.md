<!-- Made by tools/docs/lua_api.py from the source and data/lua-api.json: run its `render`, don't edit. -->

# Lua functions: start-up

Start-up: the script that mounts the game's files before anything else runs. 1 functions, 0 of them added by this engine ([only those](lua-added.md)). The text beside a function is the engine's own help line, the one the console command `LUADOC` prints, without the call it starts with. The small line under it has the arguments and what the function returns, with types where they are known: for the game's functions from FAF's annotated engine Lua, for the others from the help line's call or the notes kept for them. A method is called on its object (`unit:GetArmy()`), which is not listed as an argument. The name of a function this engine added or changed leads to its own section: its call with types, each argument and return value, and an example where one is written.

## Global functions

| Function | Help | Added |
|---|---|---|
| `SHGetFolderPath` | (name, create?) -- Interface to Win32 SHGetFolderPath api<br><sub>Arguments: `name: Win32SHFolderPath`, `create: boolean` (optional) · Returns: `FileName`</sub> |  |
