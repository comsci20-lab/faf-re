-- The score panel's FPS meter for Remastered UI look (Options > Interface): frames per second with a small line of
-- the last frame times, at the right end of the panel's map line, coloured green at 60 and above, amber from 30, red
-- below. A click opens the frame-time graph inside the panel below the line (the last 120 frames, with the 60 and 144 FPS
-- lines, the frame time, 1% low, sim speed and ping); the panel grows while it is open. Frame times come from this control's own frame updates. With the option off it
-- shows nothing.

local Bitmap = import('/lua/maui/bitmap.lua').Bitmap
local Group = import('/lua/maui/group.lua').Group
local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local UIUtil = import('/lua/ui/uiutil.lua')
local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')

local Scale = LayoutHelpers.ScaleNumber
local kHistory = 120
local kSpark = 30
local kGood, kFair, kBad = 'ff8fe06a', 'ffffc04a', 'ffff5a4a'

local meter = false

local function Rect(parent, color, depth)
    local r = Bitmap(parent)
    r:SetSolidColor(color)
    r:DisableHitTest()
    r.Depth:Set(function() return parent.Depth() + (depth or 1) end)
    return r
end

local function Text(parent, text, size, color, depth)
    local t = UIUtil.CreateText(parent, text, size, UIUtil.bodyFont)
    t:SetColor(color)
    t:DisableHitTest()
    t.Depth:Set(function() return parent.Depth() + (depth or 3) end)
    return t
end

local function ColorFor(fps)
    return fps >= 60 and kGood or fps >= 30 and kFair or kBad
end

-- An SVG document `w` by `h` pixels around `body`, as a picture path, or nil without the engine's SVG pictures.
local function Picture(w, h, body)
    local svg = rawget(_G, 'ScfaUi_Svg')
    if not svg or w <= 0 or h <= 0 then
        return nil
    end
    return svg(w, h, { '<svg xmlns="http://www.w3.org/2000/svg" width="' .. w .. '" height="' .. h .. '">' .. body ..
        '</svg>' })
end

-- One segment of a line, `w` pixels wide, falling `rise` pixels (negative: climbing), with a margin of `pad` around
-- it for the round ends. A plot asks for each distinct segment once, so the pictures stay few however long the game
-- runs (a fresh picture of the whole line each update would pile up in the engine's cache).
local pieces = {}
local function LinePiece(w, rise, color, stroke)
    local pad = math.ceil(stroke) + 1
    local key = 'l' .. w .. '|' .. rise .. '|' .. color .. '|' .. stroke
    local path = pieces[key]
    if path == nil then
        local a = math.abs(rise)
        path = Picture(w + 2 * pad, a + 2 * pad, string.format(
            '<path d="M%d %d L%d %d" fill="none" stroke="#%s" stroke-width="%.2f" stroke-linecap="round"/>',
            pad, pad + (rise < 0 and a or 0), pad + w, pad + (rise > 0 and a or 0), string.sub(color, 3), stroke)) or false
        pieces[key] = path
    end
    return path or nil, pad
end

-- The soft fill under one segment, between the line and the lower of its two ends.
local function FillPiece(w, rise, color)
    local key = 'f' .. w .. '|' .. rise .. '|' .. color
    local path = pieces[key]
    if path == nil then
        local a = math.abs(rise)
        path = Picture(w, a, string.format('<path d="M0 %d L%d %d L%d %d L0 %d Z" fill="#%s" fill-opacity=".16"/>',
            rise < 0 and a or 0, w, rise > 0 and a or 0, w, a, a, string.sub(color, 3))) or false
        pieces[key] = path
    end
    return path or nil
end

local function Piece(parent, depth)
    local b = Bitmap(parent)
    b:DisableHitTest()
    b.Depth:Set(function() return parent.Depth() + depth end)
    b.Left:Set(0)
    b.Top:Set(0)
    b.Width:Set(0)
    b.Height:Set(0)
    return b
end

local function Place(b, path, left, top, w, h)
    if not path or w <= 0 or h <= 0 then
        b.Width:Set(0)
        b.Height:Set(0)
        return
    end
    if b._path ~= path then
        b._path = path
        b:SetTexture(path)
    end
    b.Left:Set(left)
    b.Top:Set(top)
    b.Width:Set(w)
    b.Height:Set(h)
end

-- Whether the engine draws a line graph on a bitmap as GPU shapes (Bitmap:SetPlot); then the graph is one bitmap.
local function GpuPlots()
    return rawget(_G, 'ScfaUi_ShapesActive') ~= nil and ScfaUi_ShapesActive() and moho.bitmap_methods.SetPlot ~= nil
end

-- The pieces of the picture-drawn line (where the engine can't draw shapes): one picture per segment, made when
-- first needed.
local function Pieces(plot)
    if plot.lines[1] or plot.count < 2 then
        return
    end
    for i = 1, plot.count - 1 do
        plot.lines[i] = Piece(plot.parent, 3)
        if plot.fill then
            plot.tris[i] = Piece(plot.parent, 2)
            -- every edge set from the start: an edge left to Maui's defaults (top from bottom and back) is circular, and
            -- the control is then drawn from the screen's corner
            plot.rects[i] = Rect(plot.parent, '00000000', 2)
            plot.rects[i].Left:Set(0)
            plot.rects[i].Top:Set(0)
            plot.rects[i].Width:Set(0)
            plot.rects[i].Height:Set(0)
        end
        if plot.parts then
            table.insert(plot.parts, plot.lines[i])
        end
    end
end

-- The design's line through the last `count` frame times inside `area`, `stroke` layout units thick, with its soft
-- fill below when `fill` is set; `parts` collects the pieces the meter shows and hides.
local function Plot(parent, area, count, stroke, fill, parts)
    local plot = { parent = parent, area = area, count = count, width = stroke, stroke = Scale(stroke), fill = fill,
        parts = parts, lines = {}, tris = {}, rects = {}, values = {} }
    if GpuPlots() then
        local b = Bitmap(parent)
        b:DisableHitTest()
        b.Depth:Set(function() return parent.Depth() + 3 end)
        b.Left:Set(area.Left)
        b.Top:Set(area.Top)
        b.Width:Set(area.Width)
        b.Height:Set(area.Height)
        -- the engine can't draw it any more (renderer changed, GPU interface pass off): pictures from then on, made
        -- now so the next update draws them; the empty bitmap leaves the parts the meter shows again
        b.OnShapesUnavailable = function(self)
            plot.gpu = nil
            if parts then
                for i, part in parts do
                    if part == self then
                        table.remove(parts, i)
                        break
                    end
                end
            end
            self:Hide()
            Pieces(plot)
        end
        plot.gpu = b
        if parts then
            table.insert(parts, b)
        end
    else
        Pieces(plot)
    end
    return plot
end

-- Draws `plot` for `history` (seconds per frame), full height at `top` seconds.
local function DrawPlot(plot, history, color, top)
    local n = table.getn(history)
    local count = plot.count
    if plot.gpu then
        local values = plot.values
        local m = math.min(n, count)
        for i = 1, m do
            values[i] = history[n - m + i]
        end
        for i = m + 1, table.getn(values) do
            values[i] = nil
        end
        plot.gpu:SetPlot(values, top, color, plot.width, plot.fill and ('29' .. string.sub(color, 3)) or nil, count)
        return
    end
    Pieces(plot)
    local area = plot.area
    local left, bottom, height = area.Left(), area.Bottom(), area.Height()
    local step = area.Width() / (count - 1)
    local function Y(v)
        return math.floor(bottom - math.min(1, v / top) * height + 0.5)
    end
    local fill = '29' .. string.sub(color, 3)
    for i = 1, count - 1 do
        local a, b = history[n - count + i], history[n - count + i + 1]
        local line, tri, rect = plot.lines[i], plot.tris[i], plot.rects[i]
        if a and b then
            local x0 = math.floor(left + (i - 1) * step + 0.5)
            local w = math.max(1, math.floor(left + i * step + 0.5) - x0)
            local y0, y1 = Y(a), Y(b)
            local rise = y1 - y0
            local high, low = math.min(y0, y1), math.max(y0, y1)
            local path, pad = LinePiece(w, rise, color, plot.stroke)
            Place(line, path, x0 - pad, high - pad, w + 2 * pad, low - high + 2 * pad)
            if tri then
                Place(tri, rise ~= 0 and FillPiece(w, rise, color), x0, high, w, low - high)
                if rect._fill ~= fill then
                    rect._fill = fill
                    rect:SetSolidColor(fill)
                end
                rect.Left:Set(x0)
                rect.Top:Set(low)
                rect.Width:Set(w)
                rect.Height:Set(math.max(0, bottom - low))
            end
        else
            Place(line, nil)
            if tri then
                Place(tri, nil)
                rect.Height:Set(0)
            end
        end
    end
end

-- A dashed level line across `area` at `seconds`, as in the design (2 on, 4 off); `top()` is the graph's full height
-- in seconds now.
local function Level(parent, area, seconds, top)
    local b = Piece(parent, 4)
    local w = math.floor(area.Width())
    Place(b, Picture(w, 1, '<path d="M0 .5H' .. w .. '" stroke="#6a98a2" stroke-opacity=".7" stroke-dasharray="' ..
        Scale(2) .. ' ' .. Scale(4) .. '"/>'), area.Left(), 0, w, 1)
    b.Left:Set(area.Left)
    b.Top:Set(function() return math.floor(area.Bottom() - seconds / top() * area.Height()) end)
    return b
end

-- The graph's height inside the panel, in layout units: gap, hairline, graph area, gap.
local kGraphUnits = 50
-- The graph area's full height, in seconds (the design's 20 ms).
local kGraphTop = 1 / 50

-- The full height to draw `history` at: the design's 20 ms, doubled up to 160 ms until it holds the second slowest
-- frame (the one 1% low reads), so a game under 50 FPS still shows its line and not a bar pinned at the top.
local function GraphTop(history)
    local worst, second = 0, 0
    for _, v in history do
        if v > worst then
            worst, second = v, worst
        elseif v > second then
            second = v
        end
    end
    local top = kGraphTop
    while top < 0.16 and second > top do
        top = top * 2
    end
    return top
end

-- The open graph, below `line` and inside its group, which the score hook grows by kGraphUnits.
local function Graph(line)
    local group = line:GetParent()
    local graph = Group(group)
    graph.Left:Set(group.Left)
    graph.Width:Set(group.Width)
    graph.Top:Set(line.Bottom)
    LayoutHelpers.SetHeight(graph, kGraphUnits)
    graph.Depth:Set(function() return line.Depth() + 2 end)
    graph:DisableHitTest(true)
    local hair = Rect(graph, '806a98a2', 0)
    hair.Left:Set(graph.Left)
    hair.Width:Set(graph.Width)
    hair.Top:Set(function() return graph.Top() + Scale(4) end)
    hair.Height:Set(1)
    local area = Group(graph)
    LayoutHelpers.AtLeftTopIn(area, graph, 0, 10)
    LayoutHelpers.SetDimensions(area, 200, 35)
    -- the design's dark plate with a dim rim, a pixel outside the line's area
    local back = Piece(graph, 0)
    local bw, bh = math.floor(area.Width()) + 4, math.floor(area.Height()) + 2
    local box = rawget(_G, 'ScfaUi_Box')
    Place(back, box and box(bw, bh, 0, 'bf03070a', '806a98a2', 1), 0, 0, bw, bh)
    back.Left:Set(function() return area.Left() - 2 end)
    back.Top:Set(function() return area.Top() - 1 end)
    graph.mArea = area
    graph.mPlot = Plot(graph, area, kHistory, 1.1, true)
    graph.mTop = kGraphTop
    graph.mLevels = {}
    for _, mark in { { 1 / 30, '30' }, { 1 / 60, '60' }, { 1 / 144, '144' } } do
        local line = Level(graph, area, mark[1], function() return graph.mTop end)
        local label = Text(graph, mark[2] .. ' FPS', 7, 'ff8fb4bc', 4)
        label.Left:Set(function() return area.Right() - Scale(2) - label.Width() end)
        label.Top:Set(function() return line.Top() + 1 end)
        table.insert(graph.mLevels, { mark[1], line, label })
    end
    graph.mRows = {}
    for i, name in { 'Frame time', '1% low', 'Sim speed', 'Ping' } do
        local top = 10 + (i - 1) * 9
        local label = Text(graph, name, 9, 'ff8fb4bc')
        LayoutHelpers.AtLeftTopIn(label, graph, 213, top - 1)
        local value = Text(graph, '', 9, 'ffffffff')
        value:SetFont(UIUtil.bodyFont, 9)
        value.Left:Set(function() return graph.Left() + Scale(299) - value.Width() end)
        value.Top:Set(label.Top)
        graph.mRows[i] = value
    end
    return graph
end

-- The highest ping to another connected player, or nil alone.
local function Ping()
    local worst = nil
    for _, client in GetSessionClients() or {} do
        if client.connected and not client['local'] and client.ping then
            worst = math.max(worst or 0, client.ping)
        end
    end
    return worst
end

--- Puts the meter on `line`, the score panel's map line, inside `panel` (the panel's background group). `grow(units)`
--- makes the panel that much taller while the graph is open below the line.
function Attach(line, panel, grow)
    if meter then
        meter:Destroy()
        meter = false
    end
    if not line then
        return
    end
    local m = Group(line)
    meter = m
    LayoutHelpers.SetDimensions(m, 77, 15)
    -- a ranked game's icon keeps the line's right end (FAF's score.lua)
    local ranked = line.RankedIcon
    m.Right:Set(function()
        return ranked and ranked.Left() - Scale(3) or line.Right() + Scale(2)
    end)
    LayoutHelpers.AtVerticalCenterIn(m, line)
    -- FAF clips the map name 32 units before the line's end; with the meter shown it ends before the meter instead
    local name = line.MapName
    local function NameEnd(on)
        if name and name.SetClipToWidth then
            if on then
                name.Right:Set(function() return m.Left() - Scale(4) end)
            else
                name.Right:Set(function() return line.Right() - 32 end)
            end
            name:SetClipToWidth(true)
        end
    end
    m.Depth:Set(function() return line.Depth() + 5 end)
    local skin = UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName() or 'uef'
    local frame = Frame.Attach(m, 'btn_off', skin, 0)
    local parts = {}
    if not frame then
        local back = Rect(m, 'b304080a', 0)
        LayoutHelpers.FillParent(back, m)
        table.insert(parts, back)
    else
        for _, cell in frame.cells do
            table.insert(parts, cell.bitmap)
        end
    end
    local spark = Group(m)
    spark:DisableHitTest()
    LayoutHelpers.AtLeftTopIn(spark, m, 4, 3)
    LayoutHelpers.SetDimensions(spark, 28, 10)
    local sparkPlot = Plot(m, spark, kSpark, 1.05, false, parts)
    local number = Text(m, '--', 11, kGood)
    number:SetFont(Remaster.BoldFont(), 11) -- the design's bold number
    number.Right:Set(function() return m.Right() - Scale(19) end)
    LayoutHelpers.AtVerticalCenterIn(number, m)
    local unit = Text(m, 'FPS', 7, 'ff8fb4bc')
    unit.Left:Set(function() return number.Right() + Scale(2) end)
    LayoutHelpers.AtVerticalCenterIn(unit, m, 1)
    table.insert(parts, number)
    table.insert(parts, unit)
    import('/lua/ui/game/tooltip.lua').AddControlTooltip(m,
        { text = 'Frames per second', body = 'Click for the frame-time graph.' })

    local history = {}
    local shown = nil
    local graph = false
    local since = 1
    local function Close()
        if graph then
            graph:Destroy()
            graph = false
            m.mGraph = nil
            if grow then
                grow(0)
            end
        end
    end
    m:SetNeedsFrameUpdate(true)
    local function Tick(delta)
        local on = Remaster.Enabled() and not (panel and panel:IsHidden())
        -- FAF shows the score's rows again now and then, which shows every child: hidden parts are hidden again
        if not on and parts[1] and not parts[1]:IsHidden() then
            shown = nil
        end
        if on ~= shown then
            shown = on
            for _, part in parts do
                if on then part:Show() else part:Hide() end
            end
            -- hidden, it takes no mouse either: no tooltip and no click over the score's line
            if on then m:EnableHitTest() else m:DisableHitTest() end
            NameEnd(on)
            if not on then
                Close()
            end
        end
        if delta and delta > 0 then
            table.insert(history, delta)
            if table.getn(history) > kHistory then
                table.remove(history, 1)
            end
        end
        since = since + (delta or 0)
        if not on or since < 0.25 then
            return
        end
        since = 0
        local n = table.getn(history)
        local count = math.min(kSpark, n)
        local sum = 0
        for i = n - count + 1, n do
            sum = sum + history[i]
        end
        local fps = sum > 0 and math.floor(count / sum + 0.5) or 0
        local color = ColorFor(fps)
        number:SetText(tostring(fps))
        number:SetColor(color)
        local top = GraphTop(history)
        DrawPlot(sparkPlot, history, color, top)
        if graph then
            graph.mTop = top
            -- a level line shows while it is inside the graph and not crowded at its foot
            for _, level in graph.mLevels do
                local inside = level[1] <= top and level[1] >= top / 8
                if inside then
                    local area = graph.mArea
                    level[2].Top:Set(math.floor(area.Bottom() - level[1] / top * area.Height()))
                    level[2]:Show()
                    level[3]:Show()
                else
                    level[2]:Hide()
                    level[3]:Hide()
                end
            end
            DrawPlot(graph.mPlot, history, color, top)
            local slow = {}
            for i = 1, n do
                slow[i] = history[i]
            end
            table.sort(slow, function(a, b) return a > b end)
            local low = slow[math.min(2, n)]
            local ping = Ping()
            graph.mRows[1]:SetText(string.format('%.1f ms', count > 0 and sum / count * 1000 or 0))
            graph.mRows[2]:SetText(low and string.format('%d FPS', math.floor(1 / low + 0.5)) or '-')
            graph.mRows[3]:SetText(string.format('%+d', GetSimRate and GetSimRate() or 0))
            graph.mRows[4]:SetText(ping and string.format('%d ms', ping) or '-')
        end
    end
    local warned = false
    m.OnFrame = function(self, delta)
        local ok, why = pcall(Tick, delta)
        if not ok and not warned then
            warned = true
            WARN('FPS meter: ' .. tostring(why))
        end
    end
    m.HandleEvent = function(self, event)
        if event.Type == 'ButtonPress' and event.Modifiers.Left and shown then
            if graph then
                Close()
            else
                graph = Graph(line)
                m.mGraph = graph -- for tests
                if grow then
                    grow(kGraphUnits)
                end
                since = 1
            end
            return true
        end
        return false
    end
    m.OnDestroy = function(self)
        Close()
    end
    return m
end

--- The meter now (tests), or false.
function Current()
    return meter
end

--- A line graph inside `area` over `count` places, `stroke` layout units thick (the net graph's lanes use it too):
--- GPU shapes where the renderer draws them, else a picture per segment. DrawLine(plot, values, color, top) draws it.
function NewPlot(parent, area, count, stroke)
    return Plot(parent, area, count, stroke, false, nil)
end

function DrawLine(plot, values, color, top)
    DrawPlot(plot, values, color, top)
end
