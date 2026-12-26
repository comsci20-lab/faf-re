local A = import('/scfa/modules/lua/ui/game/matchanalysis.lua')
local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')
local N = import('/scfa/modules/lua/ui/remaster/vector.lua').Parts.N
local colors = { '49deff', 'ffbd55', 'bc94ff', '75ee99' }

local function Number(value)
    if not value then return '-' end
    if math.abs(value) >= 1e6 then return string.format('%.2fM', value / 1e6) end
    if math.abs(value) >= 10000 then return string.format('%.1fk', value / 1000) end
    if math.abs(value) < 100 and value ~= math.floor(value) then return string.format('%.1f', value) end
    return string.format('%.0f', value)
end

function Create(data, players, seconds, work)
    local timeline = A.Timeline(data, seconds, work)
    if not timeline then return nil end
    return { timeline = timeline, selected = A.Select(players, data.focusArmyIndex), group = 1, metric = 1,
        finish = timeline.count, duration = 0, offset = 0 }
end

function Draw(screen, canvas, players, x, y, width, height)
    local state, list = screen.report, screen.body
    local timeline, selected = state.timeline, state.selected
    local times, finish = timeline.times, state.finish
    local total = math.max(1, times[timeline.count])
    local start = A.Window(timeline, finish, state.duration == 0 and total or state.duration)
    local soft, core = Glass.Argb(canvas.T.soft), Glass.Argb(canvas.T.core)
    local function Text(left, top, label, color, align, bold)
        return canvas.Text(list, left, top, label, 15, color or soft, bold, align)
    end
    local function Refresh()
        ForkThread(screen.Repaint)
    end
    local function Name(left, top, label, color, room)
        local text = Text(left, top, label, color, nil, true)
        local limit = room * Glass.Px()
        if text:GetStringAdvance(label) > limit then
            repeat
                label = string.gsub(label, '.[\128-\191]*$', '')
            until label == '' or text:GetStringAdvance(label .. '...') <= limit
            text:SetText(label .. '...')
        end
    end

    -- Paginate the roster independently of the selection and the graph.
    local side = math.min(288, width * 0.24)
    local rows = math.max(1, math.floor((height - 84) / 34))
    local count = table.getn(players)
    Text(x, y + 20, 'COMPARE    ' .. table.getn(selected) .. ' / 4', core, nil, true)
    local function Page(delta)
        state.offset = math.max(0, math.min(math.floor((count - 1) / rows) * rows, state.offset + delta))
        Refresh()
    end
    if state.offset > 0 then canvas.Chip(list, x + side - 88, y, 38, '<', false, function() Page(-rows) end) end
    if state.offset + rows < count then
        canvas.Chip(list, x + side - 44, y, 38, '>', false, function() Page(rows) end)
    end
    for i = 1, math.min(rows, count - state.offset) do
        local player = players[state.offset + i]
        local slot
        for j, p in ipairs(selected) do
            if player == p then slot = j end
        end
        local top = y + i * 34 + 4
        local color = slot and 'ff' .. colors[slot] or soft
        canvas.Solid(list, x, top, side - 6, 30, 3, slot and '402280a4' or '5004090e')
        canvas.Solid(list, x, top, 4, 30, 4, color)
        Text(x + 12, top + 20, slot and tostring(slot) or '+', color)
        Name(x + 36, top + 20, player.name, color, side - 90)
        Text(x + side - 14, top + 20, player.team and player.team > 1 and 'T' .. (player.team - 1) or '-', soft, 'end')
        canvas.Area(list, x, top, side - 6, 30, 20, function(event)
            if event.Type == 'ButtonPress' and event.Modifiers.Left then
                if slot and table.getn(selected) > 1 then
                    table.remove(selected, slot)
                elseif not slot and table.getn(selected) < 4 then
                    table.insert(selected, player)
                else
                    return true
                end
                Refresh()
                return true
            end
        end)
    end
    canvas.Chip(list, x, y + height - 32, side - 6, 'Copy selected data (CSV)', false, function()
        if rawget(_G, 'CopyToClipboard') then
            CopyToClipboard(A.Export(timeline, selected))
            state.message = 'CSV copied'
            Refresh()
        end
    end)

    local left, w = x + side + 20, width - side - 20
    local function Choices(items, top, active, choose)
        local step = w / table.getn(items)
        for i, item in ipairs(items) do
            local index = i
            canvas.Chip(list, left + (i - 1) * step, top, step - 5, item[1], i == active, function()
                choose(index)
                Refresh()
            end)
        end
    end
    Choices(A.Groups, y, state.group, function(i) state.group, state.metric = i, 1 end)
    local metrics = A.Groups[state.group][2]
    Choices(metrics, y + 38, state.metric, function(i) state.metric = i end)
    local series, low, high = {}, 0, 0
    for j, player in ipairs(selected) do
        series[j] = A.Series(timeline, player, metrics[state.metric])
        for i = 1, timeline.count do
            local v = series[j][i]
            if v then low, high = math.min(low, v), math.max(high, v) end
        end
    end
    if high == low then high = low + 1 end

    local gx, gy, gw, gh = left + 72, y + 92, w - 104, height - 310
    local function X(i) return gx + gw * times[i] / total end
    local function Y(v) return gy + gh * (high - v) / (high - low) end
    canvas.Solid(list, gx, gy, gw, gh, 2, '90030910')
    canvas.Solid(list, X(start), gy, X(finish) - X(start) + 1, gh, 3, '202299bb')
    for i = 0, 4 do
        local v = low + (high - low) * i / 4
        canvas.Solid(list, gx, Y(v), gw, 1, 4, '404e8295')
        Text(gx - 10, Y(v) + 5, Number(v), soft, 'end')
        Text(gx + gw * i / 4, gy + gh + 20, A.Clock(total * i / 4), soft, 'middle')
    end
    canvas.Picture(list, gx - 5, gy - 5, gw + 10, gh + 10, 7, 'analysis', function()
        local svg = {}
        for j, values in ipairs(series) do
            local path = {}
            for i = 1, timeline.count do
                if values[i] then
                    local cx, cy = N(X(i)), N(Y(values[i]))
                    table.insert(path, (values[i - 1] and 'L' or 'M') .. cx .. ' ' .. cy)
                    if i == finish or i == start or (not values[i - 1] and not values[i + 1]) then
                        table.insert(svg, '<circle cx="' .. cx .. '" cy="' .. cy .. '" r="4" fill="#' .. colors[j] .. '"/>')
                    end
                end
            end
            if table.getn(path) > 0 then
                table.insert(svg, '<path d="' .. table.concat(path) .. '" fill="none" stroke="#' .. colors[j] ..
                    '" stroke-width="2.5" stroke-linejoin="round"/>')
            end
        end
        return table.concat(svg)
    end)
    canvas.Solid(list, X(finish), gy, 1, gh, 6, 'aaffffff')
    canvas.Area(list, gx, gy, gw, gh, 20, function(event)
        if event.Type == 'ButtonPress' and event.Modifiers.Left then
            state.finish = A.Nearest(timeline, ((event.MouseX - screen.panel.Left()) / Glass.Px() - gx) * total / gw)
            Refresh()
            return true
        end
    end)

    local row = gy + gh + 33
    canvas.Chip(list, left, row, 104, 'Full game', state.duration == 0 and finish == timeline.count, function()
        state.duration, state.finish = 0, timeline.count
        Refresh()
    end)
    canvas.Chip(list, left + 112, row, 94, 'Up to 3m', state.duration == 180, function()
        state.duration = 180
        Refresh()
    end)
    local swing = A.Swing(timeline, series[1], 180)
    if swing then
        canvas.Chip(list, left + 214, row, 228, 'P1 biggest 3m swing  ' .. A.Clock(times[swing]), false, function()
            state.duration, state.finish = 180, swing
            Refresh()
        end)
    end
    Text(left + w - 6, row + 20, state.message or 'Click graph to set end time', core, 'end')
    state.message = nil
    local function Line(top, name, a, b, delta, first, color)
        Name(left + 6, top, name, color, w * 0.31)
        Text(left + w * 0.43, top, a, color, 'end')
        Text(left + w * 0.60, top, b, color, 'end')
        Text(left + w * 0.77, top, delta, color, 'end')
        Text(left + w - 6, top, first, color, 'end')
    end
    local units = state.group >= 4
    Line(row + 56, 'PLAYER', A.Clock(times[start]), A.Clock(times[finish]), 'CHANGE', units and 'FIRST SEEN' or 'PEAK AT', soft)
    for j, player in ipairs(selected) do
        local values, index = series[j], nil
        for i = 1, finish do
            if values[i] and ((units and not index and values[i] > 0) or
                (not units and i >= start and (not index or values[i] > values[index]))) then index = i end
        end
        local a, b = values[start], values[finish]
        local delta = a and b and b - a
        local top = row + 56 + j * 26
        canvas.Solid(list, left, top - 19, w, 24, 3, '4201090d')
        Line(top, j .. '   ' .. player.name, Number(a), Number(b),
            (delta and delta > 0 and '+' or '') .. Number(delta), index and A.Clock(times[index]) or '-', 'ff' .. colors[j])
    end
end
