<!-- Made by tools/docs/lua_api.py from the source and data/lua-api.json: run its `render`, don't edit. -->

# Lua: `FafChat_` functions

8 functions this engine adds or changes. [All of them](../lua-added.md) · [the reference](../README.md)

## FafChat_Channel

```lua
table FafChat_Channel( string channel )
```

*Interface · since 2026.11.016 · [source](../../../src/moho/app/OnlineLauncher.cpp)*

A channel's topic and users.

**Arguments**

1. `string` **channel**: the channel's name, such as `'#aeolus'`

**Returns**

1. `table`: `topic` and `users` (a list of nicks)

## FafChat_Join

```lua
boolean, string FafChat_Join( string channel )
```

*Interface · since 2026.11.016 · [source](../../../src/moho/app/OnlineLauncher.cpp)*

Joins a channel.

**Arguments**

1. `string` **channel**: the channel's name

**Returns**

1. `boolean` **ok**: true when it worked
2. `string` **why**: the reason when it did not

## FafChat_Leave

```lua
boolean, string FafChat_Leave( string channel )
```

*Interface · since 2026.11.016 · [source](../../../src/moho/app/OnlineLauncher.cpp)*

Leaves a channel.

**Arguments**

1. `string` **channel**: the channel's name

**Returns**

1. `boolean` **ok**: true when it worked
2. `string` **why**: the reason when it did not

## FafChat_Lines

```lua
table FafChat_Lines( string channel, number from )
```

*Interface · since 2026.11.016 · [source](../../../src/moho/app/OnlineLauncher.cpp)*

A channel's lines from a number on.

**Arguments**

1. `string` **channel**: the channel's name
2. `number` **from**: the number of the first line wanted; lines are counted from 0

**Returns**

1. `table`: `total` (lines the channel has had) and `lines`, a list of `{ from, text, time }`

**Example**

Reading only what is new since the last call.

```lua
local seen = 0
local function Poll()
    local got = FafChat_Lines('#aeolus', seen)
    for _, line in got.lines do
        AddLine(line.from, line.text)
    end
    seen = got.total
end
```

## FafChat_Private

```lua
FafChat_Private( string nick )
```

*Interface · since 2026.11.016 · [source](../../../src/moho/app/OnlineLauncher.cpp)*

A private conversation with that player among the channels.

**Arguments**

1. `string` **nick**: the player's nick

## FafChat_Say

```lua
boolean, string FafChat_Say( string channel, string text )
```

*Interface · since 2026.11.016 · [source](../../../src/moho/app/OnlineLauncher.cpp)*

Says it in the channel.

**Arguments**

1. `string` **channel**: the channel's name
2. `string` **text**: what to say

**Returns**

1. `boolean` **ok**: true when it worked
2. `string` **why**: the reason when it did not

## FafChat_Start

```lua
boolean, string FafChat_Start()
```

*Interface · since 2026.11.016 · [source](../../../src/moho/app/OnlineLauncher.cpp)*

Signs in to the FAF server's chat.

**Returns**

1. `boolean` **ok**: true when it worked
2. `string` **why**: the reason when it did not

## FafChat_Status

```lua
table FafChat_Status()
```

*Interface · since 2026.11.016 · [source](../../../src/moho/app/OnlineLauncher.cpp)*

The chat's state, nick and channels.

**Returns**

1. `table`: `state`, `message`, `nick` and `channels` (a list of names)
