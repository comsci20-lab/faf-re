-- Where the parts of the room before a game stand: plain arithmetic on the window's size in units. Nothing here looks at
-- a control, so a test can try every window there is (tests/lua/LuaLobbyRoomTests.cpp).
--
-- The seats are at the left, as high as all of them need; under them the chat and the card with the mods and the
-- observers. At the right the map, as large as its column and the options under it allow. On a window more than twice as
-- wide as high the options get a column of their own, and past 2.7 times the height both sides stay free.

local kGap = 14
-- A seat's line: the least a mouse hits, what it has with room for it, the most, and a finger's.
local kLeastRow, kMouseRow, kMostRow, kTouchRow = 24, 30, 44, 40
-- What the chat and the card beside it need at least, and the map's card for the four start modes in one line.
local kLower, kLeastMapCard = 190, 330

local function Clamp(value, least, most)
    return math.max(least, math.min(most, value))
end

local function Box(x, y, w, h)
    local function Whole(value) return math.floor(value + 0.5) end
    return { x = Whole(x), y = Whole(y), w = Whole(w), h = Whole(h) }
end

--- The part of a window of `width` x `height` units that the room uses: where it starts and how wide it is.
function Across(width, height)
    local used = math.min(width, height * 2.7)
    return math.floor((width - used) / 2), math.floor(used)
end

-- The seat table's columns from left to right with their widths; `drop`: which goes first when the table is narrow;
-- `most`: what it grows to with room to spare, the team first (88 cuts "Team 1" in Russian and its number with it).
local kColumns = {
    { key = 'number', w = 20 }, { key = 'flag', w = 24, drop = 4 }, { key = 'rating', w = 42, drop = 5 },
    { key = 'games', w = 44, drop = 1 }, { key = 'name', w = 150, most = 300 }, { key = 'color', w = 52 },
    { key = 'faction', w = 128, slim = 54 }, { key = 'team', w = 88, most = 108 }, { key = 'cpu', w = 74, drop = 2 },
    { key = 'link', w = 54, drop = 3 }, { key = 'ping', w = 54 }, { key = 'ready', w = 44 }, { key = 'menu', w = 28 },
}
local kSoloLeavesOut = { flag = true, rating = true, games = true, link = true, ping = true, ready = true }

--- The columns of a seat table `width` units wide: a list of { key, x, w } from the left. `solo`: nobody else plays.
function SeatColumns(width, solo)
    local gap, pad = 10, 10
    local columns = {}
    for _, column in kColumns do
        if not (solo and kSoloLeavesOut[column.key]) then
            table.insert(columns, { key = column.key, w = column.w, drop = column.drop, slim = column.slim, most = column.most })
        end
    end
    local function Need()
        local need = gap * (table.getn(columns) - 1) + 2 * pad
        for _, column in columns do
            need = need + column.w
        end
        return need
    end
    if Need() > width then
        for _, column in columns do
            column.w = column.slim or column.w
        end
    end
    for order = 1, 5 do
        if Need() > width then
            for index, column in columns do
                if column.drop == order then
                    table.remove(columns, index)
                    break
                end
            end
        end
    end
    local name = nil
    for _, column in columns do
        if column.key == 'name' then
            name = column
        end
    end
    if Need() > width then
        name.w = math.max(70, name.w - (Need() - width))
    end
    local spare = math.max(0, width - Need())
    for _, key in { 'team', 'name' } do
        for _, column in columns do
            if column.key == key then
                local more = math.min(spare, math.max(0, column.most - column.w))
                column.w = column.w + more
                spare = spare - more
            end
        end
    end
    local between = gap + math.min(44, math.floor(spare / (table.getn(columns) - 1)))
    name.w = name.w + spare - (between - gap) * (table.getn(columns) - 1)
    local x = pad
    for _, column in columns do
        column.x = x
        x = x + column.w + between
    end
    return columns
end

--- The room's parts in a window of `width` x `height` units: boxes { x, y, w, h } for seats, chat, side, map and
--- options, `row` the height of a seat's line, and `cut` when the seats or the options have no room. want: seats, touch,
--- and what the room's own pieces take: head and foot (the lines over and under everything), edge (the free sides), over (from the
--- seat table's top to its first line), facts (the lines under the map's picture).
function Room(width, height, want)
    local room = { kind = (width / height > 2.05 and width > 1700) and 'ultra' or 'full' }
    local top, bottom = want.head + kGap, height - want.foot - kGap
    local body = bottom - top
    -- Right: the map, as large as its column and the options under it allow.
    local rules, title = math.max(190, body * 0.27), want.touch and 42 or 38
    if room.kind == 'ultra' then
        local map = math.min(body - want.facts - title, width * 0.36)
        local options = Clamp(width * 0.16, 320, 420)
        room.options = Box(width - want.edge - options, top, options, body)
        room.map = Box(room.options.x - kGap - map, top, map, map + want.facts + title)
        room.map.h = math.min(room.map.h, body)
    else
        local map = Clamp(math.min(body - rules - kGap - want.facts - title, width * 0.34), 250, 620)
        local card = math.max(map, kLeastMapCard)
        room.map = Box(width - want.edge - card, top, card, map + want.facts + title)
        room.options = Box(room.map.x, room.map.y + room.map.h + kGap, card, bottom - room.map.y - room.map.h - kGap)
    end
    local right = room.map.x - kGap
    -- Left: the seats take what all of them need; what is over goes to the chat under them.
    local left = right - want.edge
    local row = Clamp((body - kLower - kGap - want.over) / want.seats, want.touch and kTouchRow or kLeastRow,
        want.touch and kMostRow + 4 or Clamp(body / 18, kMouseRow, kMostRow))
    room.row = math.floor(row)
    local all = want.over + room.row * want.seats
    room.seats = Box(want.edge, top, left, math.min(all, body - kLower - kGap))
    room.cut = all > room.seats.h or room.options.h < 120
    local y = room.seats.y + room.seats.h + kGap
    local side = Clamp(left * 0.3, 264, 340)
    room.chat = Box(want.edge, y, left - side - kGap, bottom - y)
    room.side = Box(right - side, y, side, bottom - y)
    return room
end
