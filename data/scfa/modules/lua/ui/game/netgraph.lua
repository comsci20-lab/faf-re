-- The net graph (console net_Graph 0-3, Shift+F11 steps through it): what the game's link does, every tenth of a second,
-- at the lower right above the build bar, as the design draws it (netgraph in the mockup). 1: two lines and a strip of
-- beats. 2: frame, beat and ping lanes with a read-out. 3: adds every player's link (peer to peer) or the server's lanes
-- and the own-unit prediction (a game on a server). The numbers are the engine's (ScfaNet_Graph, ScfaNet_Links): beats
-- of orders in hand, who the sim waits for and how long, pings; or the server's views in the buffer against its target,
-- late, made-up and missing views, catch-ups, bytes by lane and prediction counts. Point at the lanes to hold the graph
-- and read one sample.

local Bitmap = import('/lua/maui/bitmap.lua').Bitmap
local Group = import('/lua/maui/group.lua').Group
local UIUtil = import('/lua/ui/uiutil.lua')
local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')
local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')
local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')
local FpsMeter = import('/scfa/modules/lua/ui/remaster/fpsmeter.lua')

local P = Vector.Parts
local N = P.N
local Argb = Glass.Argb

local kBeats = 64      -- samples shown: 6.4 s
local kTick = 0.1      -- seconds between samples
local kRight, kBottom = 30, 184 -- the panel's right and bottom edges from the screen's, design pixels
local K = { ok = '7fe08a', warn = 'ffcf3a', bad = 'ff5a4a', made = 'b896ff', fast = '5fb8ff', res = 'ffa64a',
    good = '8fe06a', text = 'eef5f6', red = 'ffd2cc' }
local kPeerColors = { '6fd3e2', 'ff5a4a', '86e62a', 'eebf3a', 'ff8fd0', 'b896ff', 'ffa64a', 'ffffff', '5fb8ff',
    'c4ff4a', 'ff2a1c', '8fb4bc' }

local state = false

-- ---------------------------------------------------------------------------------------------------------------------
-- What the engine says

local function Graph(levelOnly)
    local fn = rawget(_G, 'ScfaNet_Graph')
    if not fn then
        return { level = 0, mode = 'none' }
    end
    local ok, info = pcall(fn, levelOnly and true or nil)
    return ok and info or { level = 0, mode = 'none' }
end

local function Links()
    local fn = rawget(_G, 'ScfaNet_Links')
    if not fn then
        return nil
    end
    local ok, links = pcall(fn)
    return ok and links or nil
end

local function Clock(seconds)
    local s = math.floor(seconds or 0)
    return string.format('%d:%02d', math.floor(s / 60), math.mod(s, 60))
end

local function Signed(v)
    v = math.floor((v or 0) + 0.5)
    return v >= 0 and ('+' .. v) or tostring(v)
end

local function Median(list)
    local copy = {}
    for _, v in list do
        table.insert(copy, v)
    end
    table.sort(copy)
    local n = table.getn(copy)
    return n > 0 and copy[math.floor(n / 2) + 1] or 0
end

local function PingColor(ms)
    if not ms then return K.text end
    return ms < 200 and K.ok or ms < 400 and K.warn or K.bad
end

-- An army's colour for a player's name, so the lanes match the score panel; a fixed one where it has none.
local function PeerColor(name, index)
    local armies = rawget(_G, 'GetArmiesTable') and GetArmiesTable()
    if armies and armies.armiesTable then
        for _, army in armies.armiesTable do
            if army.nickname == name and army.color then
                return string.sub(army.color, -6)
            end
        end
    end
    return kPeerColors[math.mod((index or 1) - 1, table.getn(kPeerColors)) + 1]
end

-- ---------------------------------------------------------------------------------------------------------------------
-- One sample a tenth of a second (wall clock: a wait has no beats)

local function Delta(now, before, key)
    if not now or not before then return 0 end
    return math.max(0, (now[key] or 0) - (before[key] or 0))
end

local function TakeSample(s, info)
    local frames = s.frames
    local b = { fa = 0, fm = 0, time = GameTime and GameTime() or 0, tick = GameTick and GameTick() or 0 }
    if frames.count > 0 then
        b.fa = frames.sum / frames.count * 1000
        b.fm = frames.worst * 1000
    end
    s.frames = { count = 0, sum = 0, worst = 0 }
    b.mode = info.mode
    local links = s.level >= 2 and Links() or nil
    if links and links.peers then
        local res, cop, sent, received = 0, 0, 0, 0
        local before = s.lastLinks or {}
        for _, peer in links.peers do
            local old = before[peer.id]
            res = res + Delta(peer, old, 'resends')
            cop = cop + Delta(peer, old, 'copies') -- sent twice on purpose while the link resends (#799)
            sent = sent + Delta(peer, old, 'sent')
            received = received + Delta(peer, old, 'received')
        end
        local keep = {}
        for _, peer in links.peers do
            keep[peer.id] = peer
        end
        s.lastLinks = keep
        b.res, b.cop, b.sent, b.received = res, cop, sent, received
        s.links = links
    end
    if info.mode == 'peer' then
        b.beat = info.beat
        b.ready = info.ready or 0
        b.pending = info.pending or 0
        b.queued = info.queued or 0
        b.sim = info.simStepMs or 0
        b.speed = { info.wantedSpeed or 0, info.realSpeed or 0, info.topSpeed or 0 }
        local paused = rawget(_G, 'SessionIsPaused') and SessionIsPaused()
        local still = s.lastBeat ~= nil and info.beat == s.lastBeat
        b.stall = still and not paused and b.ready <= 0 and (info.wait or 'none') ~= 'none'
        s.lastBeat = info.beat
        b.ping = {}
        s.clients = info.clients or {}
        s.localClient = info.localClient
        for _, client in s.clients do
            if client.client ~= info.localClient and not client.ejecting then
                b.ping[client.client] = client.ping
            end
        end
        if b.stall and info.waitFor and info.waitFor[1] then
            b.who = info.waitFor[1]
        end
        local t = s.tot
        if b.stall then
            local prev = s.hist[table.getn(s.hist)]
            if not (prev and prev.stall) then
                t.stalls = t.stalls + 1
            end
            t.stallSeconds = t.stallSeconds + kTick
            t.lastAt, t.who = b.time, b.who
        end
        t.res = t.res + (b.res or 0)
    elseif info.mode == 'server' then
        local buffer = info.buffer or {}
        local before = s.lastServer
        b.depth = buffer.depth or 0
        b.target = buffer.target or 0
        b.view = 'real'
        if before then
            if Delta(buffer, before.buffer, 'missing') > 0 or Delta(buffer, before.buffer, 'stalls') > 0 or
                (buffer.stallSeconds or 0) > (before.buffer.stallSeconds or 0) then
                b.view = 'none'
            elseif Delta(buffer, before.buffer, 'madeUp') > 0 then
                b.view = 'made'
            elseif Delta(buffer, before.buffer, 'late') > 0 then
                b.view = 'late'
            end
            b.catch = Delta(buffer, before.buffer, 'catchUps') > 0
            local bytes = 0
            b.lanes = {}
            for i, lane in info.lanes or {} do
                local old = before.lanes and before.lanes[i]
                b.lanes[i] = Delta(lane, old, 'total')
                bytes = bytes + b.lanes[i]
            end
            b['in'] = bytes
            local p, q = info.predict or {}, before.predict or {}
            local corrections = Delta(p, q, 'corrections')
            b.corr = corrections > 0 and Delta(p, q, 'correctionSum') / corrections or 0
        end
        s.lastServer = { buffer = buffer, lanes = info.lanes, predict = info.predict }
        s.server = info
        b.rtt = info.link and info.link.rtt or nil
    end
    table.insert(s.hist, b)
    while table.getn(s.hist) > kBeats do
        table.remove(s.hist, 1)
    end
end

-- ---------------------------------------------------------------------------------------------------------------------
-- Where everything sits (design pixels in the panel), as the mockup's ngGeo

local function Geometry(level, peer, rows3)
    local w = level == 1 and 520 or level == 2 and 570 or 660
    local g = { L = level, P = peer, w = w, X = 16, R = w - 16 }
    if level == 1 then
        g.h, g.GX, g.GW = 80, 16, w - 32
        g.ln = { bt = { 52, 18 } }
    else
        local det = level == 3 and (32 + rows3 * 20) or 0
        local y = 36 + det
        g.ln, g.order = {}, { 'fr', 'bt', 'pg' }
        for _, lane in { { 'fr', 34 }, { 'bt', 58 }, { 'pg', 42 } } do
            g.ln[lane[1]] = { y, lane[2] }
            y = y + lane[2] + 8
        end
        g.h = y + 26 + (peer and 5 or 6) * 18 + 8
        g.GX, g.GW = 86, w - 32 - 70
        g.lg, g.ty, g.dy, g.C2 = y + 6, y + 30, 36, math.floor(w * 0.545 + 0.5)
    end
    g.bw = g.GW / kBeats
    return g
end

-- ---------------------------------------------------------------------------------------------------------------------
-- The panel

local function Destroy(s)
    if s.panel then
        for _, part in s.parts or {} do
            Glass.Detach(part)
        end
        s.panel:Destroy()
        s.panel = nil
    end
    s.built = nil
end

-- Whether the bars are drawn as GPU shapes: one bitmap per depth (a sheet) holds all its bars, sent to the engine in
-- one call when one changed, where 64 bitmaps a lane were moved edge by edge every sample (the graph's cost each 0.1 s)
local function SheetsWork(s)
    return not s.noSheets and rawget(_G, 'ScfaUi_GraphBars') ~= nil and ScfaUi_GraphBars() and
        rawget(_G, 'ScfaUi_ShapesActive') ~= nil and ScfaUi_ShapesActive() and moho.bitmap_methods.SetBars ~= nil
end

local function Sheet(s, list, depth)
    local sheet = s.sheets[depth]
    if sheet then
        return sheet
    end
    local panel = s.panel
    sheet = Bitmap(panel)
    sheet:DisableHitTest()
    sheet.Left:Set(panel.Left)
    sheet.Top:Set(panel.Top)
    sheet.Width:Set(panel.Width)
    sheet.Height:Set(panel.Height)
    sheet.Depth:Set(function() return panel.Depth() + depth end)
    sheet.bars, sheet.flat, sheet.flatN = {}, {}, 0
    -- the renderer can't draw shapes any more: the panel is built again with a bitmap per bar
    sheet.OnShapesUnavailable = function(self)
        s.noSheets = true
        s.built = nil
    end
    table.insert(list, sheet)
    s.sheets[depth] = sheet
    return sheet
end

-- The graph moves ten times a second: its lowest moving sheet begins a draw of its own, so the interface drawn before
-- it (the graph's frame, the windows around it) stays the last frame's picture on the graphics card
local function DrawApart(s)
    local first
    for depth in s.sheets or {} do
        if not first or depth < first then first = depth end
    end
    local sheet = first and s.sheets[first]
    if sheet and sheet.SetDrawApart then
        sheet:SetDrawApart(true)
    end
end

local function Rect(s, list, color, depth)
    if s.sheets and depth < 8 then
        local sheet = Sheet(s, list, depth)
        local v = { sheet = sheet, x = 0, y = 0, w = 0, h = 0, color = color }
        table.insert(sheet.bars, v)
        return v
    end
    local b = Bitmap(s.panel)
    b:DisableHitTest()
    b:SetSolidColor(color)
    b._ngColor = color
    b.Depth:Set(function() return s.panel.Depth() + depth end)
    b.Left:Set(0)
    b.Top:Set(0)
    b.Width:Set(0)
    b.Height:Set(0)
    b._ngL, b._ngT, b._ngW, b._ngH = 0, 0, 0, 0
    table.insert(list, b)
    return b
end

-- Sets one edge of a bar only when it changes: every sample redraws every bar, and most keep their place and size.
-- A bar's edges are set only here, so what it remembers is what it has.
local function Edge(b, key, edge, value)
    if b[key] ~= value then
        b[key] = value
        edge:Set(value)
    end
end

local function Hide(b)
    if b.sheet then
        if b.h ~= 0 then
            b.h = 0
            b.sheet.dirty = true
        end
        return
    end
    Edge(b, '_ngH', b.Height, 0)
end

-- Puts bar `b` at x, y, w, h design pixels in the panel, coloured `color` (or hides it with h <= 0).
local function Bar(s, b, x, y, w, h, color)
    local px = s.px
    if h <= 0 or w <= 0 then
        Hide(b)
        return
    end
    local ox, oy = math.floor(x * px), math.floor(y * px)
    if b.sheet then
        local w2, h2 = math.max(1, math.floor((x + w) * px) - ox), math.max(1, math.floor((y + h) * px) - oy)
        if b.x ~= ox or b.y ~= oy or b.w ~= w2 or b.h ~= h2 or b.color ~= color then
            b.x, b.y, b.w, b.h, b.color = ox, oy, w2, h2, color
            b.sheet.dirty = true
        end
        return
    end
    local left, top = s.panel.Left(), s.panel.Top()
    Edge(b, '_ngL', b.Left, left + ox)
    Edge(b, '_ngT', b.Top, top + oy)
    Edge(b, '_ngW', b.Width, math.max(1, math.floor((x + w) * px) - ox))
    Edge(b, '_ngH', b.Height, math.max(1, math.floor((y + h) * px) - oy))
    if b._ngColor ~= color then
        b._ngColor = color
        b:SetSolidColor(color)
    end
end

local function Chrome(s, canvas, g, sub)
    local T = canvas.T
    local w, h, L = g.w, g.h, g.L
    canvas.Glass(w, h, 8)
    canvas.Picture(s.parts, -12, -12, w + 24, h + 24, 1, 'ngframe', function()
        local d = P.Box(0, 0, w, h, 8)
        local out = P.Glass(d, 0.8) .. P.Coat(d, 0.38, '03070a') .. P.Tube(T, d, 1.1, 0.7)
        if L > 1 then
            out = out .. P.Clip(d, '<rect x="0" y="0" width="' .. w .. '" height="27" fill="#' .. T.glow ..
                '" opacity=".12"/>') .. P.Hair(T, 2, 27, w - 2, 27, 0.6)
            for _, k in g.order do
                local lane = g.ln[k]
                out = out .. '<rect x="' .. N(g.GX) .. '" y="' .. N(lane[1]) .. '" width="' .. N(g.GW) .. '" height="' ..
                    N(lane[2]) .. '" fill="#020406" opacity=".55"/>' .. P.Hair(T, g.GX, lane[1] + lane[2], g.GX + g.GW,
                    lane[1] + lane[2], 0.35)
            end
            local function Dash(y)
                return '<path d="M' .. N(g.GX) .. ' ' .. N(y) .. 'H' .. N(g.GX + g.GW) ..
                    '" stroke="#fff" stroke-dasharray="2 4" opacity=".28"/>'
            end
            local fy, fh = g.ln.fr[1], g.ln.fr[2]
            local by, bh = g.ln.bt[1], g.ln.bt[2]
            local py, ph = g.ln.pg[1], g.ln.pg[2]
            out = out .. Dash(fy + fh - 16.7 / 25 * fh)
            if g.P then
                out = out .. Dash(by + bh - 2 / 6 * bh) .. Dash(py + ph - 200 / 600 * ph) .. Dash(py + ph - 400 / 600 * ph)
            else
                out = out .. Dash(by + bh - 5 / 8 * bh) .. '<path d="M' .. N(g.GX) .. ' ' .. N(by + bh - 2 / 8 * bh) .. 'H' ..
                    N(g.GX + g.GW) .. '" stroke="#fff" opacity=".18"/>' .. Dash(py + ph - 100 / 300 * ph)
            end
            out = out .. P.Hair(T, g.X, g.ty - 17, g.R, g.ty - 17, 0.45)
            if L == 3 then
                local rows = g.rows3
                out = out .. P.Hair(T, g.X, g.dy + 19, g.R, g.dy + 19, 0.45) ..
                    P.Hair(T, g.X, g.dy + 26 + rows * 20, g.R, g.dy + 26 + rows * 20, 0.6)
                if not g.P then
                    out = out .. '<path d="M' .. N(w / 2 + 14) .. ' ' .. N(g.dy + 2) .. 'V' .. N(g.dy + 22 + rows * 20) ..
                        '" stroke="#' .. T.dim .. '" opacity=".35"/>'
                end
            end
            -- the legend's swatches
            local lx = g.X
            for _, item in s.legend do
                if item[1] == 'line' then
                    out = out .. '<path d="M' .. N(lx) .. ' ' .. N(g.lg - 4) .. 'h10" stroke="#' .. T.core ..
                        '" stroke-width="1.4"/>'
                else
                    out = out .. '<rect x="' .. N(lx) .. '" y="' .. N(g.lg - 9) .. '" width="9" height="9" rx="1.5" fill="#' ..
                        item[1] .. '"/>'
                end
                lx = lx + string.len(item[2]) * 5.9 + 26
            end
        end
        return out
    end)
    local soft = Argb(T.soft)
    if L > 1 then
        canvas.Text(s.parts, g.X, 19, 'Network', 14, Argb(T.glow), true)
        canvas.Text(s.parts, g.X + 72, 19, sub, 13, Argb(K.text))
        canvas.Text(s.parts, g.R - 60, 18.5, 'net_Graph ' .. L, 11.5, soft, false, 'end')
        local names = { fr = 'Frame', bt = g.P and 'Beats' or 'Buffer', pg = g.P and 'Ping' or 'Round trip' }
        for _, k in g.order do
            canvas.Text(s.parts, g.X, g.ln[k][1] + 11, names[k], 11.5, soft, true)
        end
        local fy, fh = g.ln.fr[1], g.ln.fr[2]
        local by, bh = g.ln.bt[1], g.ln.bt[2]
        local py, ph = g.ln.pg[1], g.ln.pg[2]
        local function Guide(y, text)
            canvas.Text(s.parts, g.GX + g.GW - 3, y - 2.5, text, 9, soft, false, 'end')
        end
        Guide(fy + fh - 16.7 / 25 * fh, '60 FPS')
        if g.P then
            Guide(by + bh - 2 / 6 * bh, '2 beats')
            Guide(py + ph - 200 / 600 * ph, '200 ms')
            Guide(py + ph - 400 / 600 * ph, '400 ms')
        else
            Guide(by + bh - 5 / 8 * bh, 'target')
            Guide(py + ph - 100 / 300 * ph, '100 ms')
        end
        local lx = g.X
        for _, item in s.legend do
            canvas.Text(s.parts, lx + 14, g.lg, item[2], 11, soft)
            lx = lx + string.len(item[2]) * 5.9 + 26
        end
        local labels = g.P and { { 'FPS', 'Ping' }, { 'Sim', 'Data' }, { 'Beats', 'Loss' }, { 'Waiting for' }, { 'Stalls' } } or
            { { 'FPS', 'Round trip' }, { 'Server', 'Data' }, { 'Buffer', 'Late' }, { 'Views' }, { 'Prediction' },
                { 'Corrections' } }
        for i, row in labels do
            for j, text in row do
                canvas.Text(s.parts, j == 1 and g.X or g.C2, g.ty + (i - 1) * 18, text, 12, soft)
            end
        end
    end
    -- the title's button: steps 1, 2, 3 and back to 1; pips show the level, the chevron whether a click grows the panel
    local bx, by = g.R - 50, L == 1 and 7 or 3.5
    canvas.Picture(s.parts, bx - 2, by - 2, 54, 24, 6, 'ngcyc' .. L, function()
        local d = P.Box(bx, by, 50, 20, 4)
        local out = '<path d="' .. d .. '" fill="#04080a" fill-opacity=".75" stroke="#' .. T.dim .. '"/>'
        for i, hh in { 5, 8, 11 } do
            out = out .. '<rect x="' .. N(bx + 8 + (i - 1) * 6) .. '" y="' .. N(by + 15.5 - hh) .. '" width="4" height="' ..
                hh .. '" rx="1" fill="#' .. (i <= L and T.core or '3a4448') .. '"/>'
        end
        local up = L < 3
        out = out .. '<path d="' .. (up and ('M' .. N(bx + 33) .. ' ' .. N(by + 12.5) .. 'l5 -5 5 5') or
            ('M' .. N(bx + 33) .. ' ' .. N(by + 7.5) .. 'l5 5 5 -5')) .. '" fill="none" stroke="#' .. T.arrow ..
            '" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/>'
        return out
    end)
    local tip = L < 3 and ('More detail: net_Graph ' .. (L + 1) .. ' (Shift+F11 steps 0, 1, 2, 3)') or
        'Back to net_Graph 1 (Shift+F11 steps 0, 1, 2, 3)'
    local hit = canvas.Area(s.parts, bx, by, 50, 20, 20, function(event, control)
        if event.Type == 'MouseEnter' then
            import('/lua/ui/game/tooltip.lua').CreateMouseoverDisplay(control, { text = 'Net graph', body = tip }, nil, true)
        elseif event.Type == 'MouseExit' then
            import('/lua/ui/game/tooltip.lua').DestroyMouseoverDisplay()
        elseif event.Type == 'ButtonPress' and event.Modifiers.Left then
            ConExecute('net_Graph ' .. (math.mod(L, 3) + 1))
            return true
        end
    end)
    hit._scfaLabel = 'net_Graph'
end

-- Builds the panel for the level, the mode and (level 3) the number of rows.
local function Build(s, level, mode, rows3)
    Destroy(s)
    local peer = mode ~= 'server'
    local g = Geometry(level, peer, rows3)
    g.rows3 = rows3
    local frame = GetFrame(0)
    local px = Glass.Px()
    local panel = Group(frame)
    panel.Left:Set(function() return frame.Right() - math.floor((kRight + g.w) * px) end)
    panel.Top:Set(function() return frame.Bottom() - math.floor((kBottom + g.h) * px) end)
    panel.Width:Set(math.floor(g.w * px))
    panel.Height:Set(math.floor(g.h * px))
    panel.Depth:Set(frame:GetTopmostDepth() + 1)
    panel:DisableHitTest()
    s.panel, s.px, s.g, s.parts = panel, px, g, {}
    s.sheets = SheetsWork(s) and {} or nil
    s.legend = peer and { { K.ok, '2+ beats in hand' }, { K.warn, '1 beat' }, { K.bad, 'none: the sim waits' },
        { K.res, 'resend' }, { 'line', 'sim step' } } or { { K.ok, 'view on time' }, { K.warn, 'late' },
        { K.made, 'made up' }, { K.bad, 'missing: the display waits' }, { K.fast, 'catch-up' }, { K.res, 'correction' } }
    local skin = Frame.Faction(UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName() or 'uef')
    local canvas = Glass.Canvas(panel, skin)
    s.canvas, s.T = canvas, canvas.T
    local players = 0
    for _ in s.clients or {} do
        players = players + 1
    end
    local sub = peer and ('Peer to peer  ·  ' .. players .. (players == 1 and ' player' or ' players') ..
        ((s.links and s.links.links == 'native') and '  ·  native ICE' or '')) or 'Client-server'
    Chrome(s, canvas, g, sub)

    -- the live parts
    local text = Argb(K.text)
    local soft = Argb(s.T.soft)
    s.bars, s.caps, s.dots = {}, {}, {}
    for i = 1, kBeats do
        s.bars[i] = Rect(s, s.parts, 'cc7fe08a', 4)
        s.caps[i] = Rect(s, s.parts, 'ffff5a4a', 5)
        s.dots[i] = Rect(s, s.parts, 'ffffa64a', 6)
    end
    s.waitText = canvas.Text(s.parts, g.GX + 4, g.ln.bt[1] + 17, '', 11.5, Argb(K.red), true)
    if level == 1 then
        s.line1a = canvas.Text(s.parts, g.X, 22, peer and 'Peer to peer' or 'Client-server', 13, Argb(s.T.glow), true)
        s.line1b = canvas.Text(s.parts, g.X + 104, 22, '', 13, text)
        s.line2 = canvas.Text(s.parts, g.X, 42, '', 12.5, text)
        return
    end
    s.frameBars = {}
    for i = 1, kBeats do
        s.frameBars[i] = Rect(s, s.parts, '4d8fe06a', 3)
    end
    local function Area(lane)
        local a = Group(panel)
        a:DisableHitTest()
        canvas.Pin(a, g.GX + g.bw / 2, g.ln[lane][1], g.GW - g.bw, g.ln[lane][2])
        return a
    end
    s.frameArea, s.pingArea = Area('fr'), Area('pg')
    s.framePlot = FpsMeter.NewPlot(panel, s.frameArea, kBeats, 1.4 * 0.8)
    s.simPlot = peer and FpsMeter.NewPlot(panel, s.frameArea, kBeats, 1.2 * 0.8) or nil
    s.pingPlots = {}
    if not peer then
        s.pingPlots[0] = FpsMeter.NewPlot(panel, s.pingArea, kBeats, 1.4 * 0.8)
    end
    s.laneValue = {
        fr = canvas.Text(s.parts, g.X, g.ln.fr[1] + 25, '', 12.5, text, true),
        bt = canvas.Text(s.parts, g.X, g.ln.bt[1] + 27, '', 12.5, text, true),
        pg = canvas.Text(s.parts, g.X, g.ln.pg[1] + 27, '', 12.5, text, true),
    }
    s.rows = {}
    for i = 1, peer and 5 or 6 do
        s.rows[i] = {
            canvas.Text(s.parts, i >= 4 and g.X + 106 or g.X + 84, g.ty + (i - 1) * 18, '', 12.5, text),
            i <= 3 and canvas.Text(s.parts, g.C2 + 72, g.ty + (i - 1) * 18, '', 12.5, text) or nil,
        }
    end
    if level == 3 then
        s.det = {}
        if peer then
            for _, c in { { g.X, 'Player' }, { g.X + 232, 'Ping', 'end' }, { g.X + 352, 'Loss', 'end' },
                { g.X + 410, 'Resends', 'end' }, { g.X + 462, 'Ahead', 'end' }, { g.X + 514, 'Behind', 'end' },
                { g.X + 562, 'Speed', 'end' }, { g.R, 'Path', 'end' } } do
                canvas.Text(s.parts, c[1], g.dy + 12, c[2], 11.5, soft, true, c[3])
            end
            for i = 1, rows3 do
                local y = g.dy + 26 + (i - 1) * 20 + 14
                s.det[i] = {
                    name = canvas.Text(s.parts, g.X, y, '', 13, text, true),
                    ping = canvas.Text(s.parts, g.X + 232, y, '', 12.5, text, true, 'end'),
                    loss = canvas.Text(s.parts, g.X + 352, y, '', 12.5, text, false, 'end'),
                    res = canvas.Text(s.parts, g.X + 410, y, '', 12.5, text, false, 'end'),
                    ahead = canvas.Text(s.parts, g.X + 462, y, '', 12.5, text, true, 'end'),
                    behind = canvas.Text(s.parts, g.X + 514, y, '', 12.5, text, false, 'end'),
                    speed = canvas.Text(s.parts, g.X + 562, y, '', 12.5, text, false, 'end'),
                    path = canvas.Text(s.parts, g.R, y, '', 12.5, text, false, 'end'),
                }
            end
        else
            canvas.Text(s.parts, g.X, g.dy + 12, 'Lane', 11.5, soft, true)
            canvas.Text(s.parts, g.X + 150, g.dy + 12, 'kB/s', 11.5, soft, true, 'end')
            canvas.Text(s.parts, g.X + 300, g.dy + 12, 'Share', 11.5, soft, true, 'end')
            canvas.Text(s.parts, g.w / 2 + 30, g.dy + 12, 'Own units', 11.5, soft, true)
            s.laneBars = {}
            for i = 1, rows3 do
                local y = g.dy + 26 + (i - 1) * 20 + 14
                s.det[i] = {
                    name = canvas.Text(s.parts, g.X, y, '', 13, text, i == rows3),
                    rate = canvas.Text(s.parts, g.X + 150, y, '', 12.5, text, true, 'end'),
                    share = canvas.Text(s.parts, g.X + 300, y, '', 12.5, soft, false, 'end'),
                    key = canvas.Text(s.parts, g.w / 2 + 30, y, '', 12.5, soft),
                    value = canvas.Text(s.parts, g.R, y, '', 12.5, text, true, 'end'),
                }
                s.laneBars[i] = Rect(s, s.parts, Argb(s.T.glow, 0.7), 4)
            end
        end
    end
    -- point at the lanes to hold the graph on one sample
    local top, bottom = g.ln.fr[1] - 4, g.ln.pg[1] + g.ln.pg[2] + 4
    canvas.Area(s.parts, g.GX, top, g.GW, bottom - top, 19, function(event, control)
        if event.Type == 'MouseMotion' or event.Type == 'MouseEnter' then
            local i = math.floor((event.MouseX - panel.Left()) / s.px - g.GX) / g.bw
            s.hover = math.max(1, math.min(table.getn(s.hist), math.floor(i) + 1))
            s.Draw()
        elseif event.Type == 'MouseExit' then
            s.hover = nil
            s.Draw()
        end
        return false
    end)
    s.card = {}
    for i = 1, 9 do
        s.card[i] = { canvas.Text(s.parts, 0, 0, '', i == 1 and 14 or 12, i == 1 and Argb(s.T.glow) or soft, i == 1),
            canvas.Text(s.parts, 0, 0, '', 12.5, text) }
    end
    s.cardBack = Rect(s, s.parts, 'eb04080a', 10)
    s.cardLine = Rect(s, s.parts, 'd9ffffff', 8)
end

-- ---------------------------------------------------------------------------------------------------------------------
-- Drawing the samples

local function SetText(t, value, color)
    if t._ngText ~= value then
        t._ngText = value
        t:SetText(value)
    end
    if color and t._ngTint ~= color then
        t._ngTint = color
        t:SetColor(color)
    end
end

local function NameOf(s, client)
    for _, c in s.clients or {} do
        if c.client == client then
            return c.name
        end
    end
    return 'player ' .. tostring(client)
end

local function Run(hist, test)
    local n, j = table.getn(hist), table.getn(hist)
    while j > 1 and test(hist[j - 1]) do
        j = j - 1
    end
    return (n - j + 1) * kTick
end

local function LastTen(hist)
    local out, n = {}, table.getn(hist)
    for i = math.max(1, n - 9), n do
        table.insert(out, hist[i])
    end
    return out
end

local function Card(s, g)
    local hist = s.hist
    local i = s.hover
    local b = i and hist[i]
    if not b then
        Hide(s.cardBack)
        Hide(s.cardLine)
        for _, row in s.card do
            SetText(row[1], '')
            SetText(row[2], '')
        end
        return
    end
    local rows = { { 'Game time', Clock(b.time) .. '.' .. math.mod(math.floor(b.tick or 0), 10) },
        { 'Frame', string.format('%.1f ms, worst %.1f', b.fa, b.fm) } }
    if g.P then
        local worst, who = nil, nil
        for client, ms in b.ping or {} do
            if not worst or ms > worst then worst, who = ms, client end
        end
        table.insert(rows, { 'Sim step', string.format('%.1f ms', b.sim or 0) })
        table.insert(rows, { 'Beats in hand', b.stall and 'none' or tostring(b.ready or 0) })
        table.insert(rows, { 'Sim waited', b.stall and ('100 ms, for ' .. NameOf(s, b.who)) or 'no' })
        table.insert(rows, { 'Slowest ping', worst and (NameOf(s, who) .. ' ' .. math.floor(worst + 0.5) .. ' ms') or '-' })
        table.insert(rows, { 'Resends', tostring(b.res or 0) })
        table.insert(rows, { 'Copies', tostring(b.cop or 0) })
    else
        local views = { real = 'on time', late = 'late', made = 'made up from the last two', none = 'none: the display waited' }
        table.insert(rows, { 'View', views[b.view] or '-' })
        table.insert(rows, { 'Buffer', b.view == 'none' and 'empty' or string.format('%.1f beats%s', b.depth or 0,
            b.catch and ', catching up' or '') })
        table.insert(rows, { 'Round trip', b.rtt and (math.floor(b.rtt + 0.5) .. ' ms') or '-' })
        table.insert(rows, { 'Correction', (b.corr or 0) > 0 and string.format('%.2f', b.corr) or 'none' })
        table.insert(rows, { 'In', math.floor(b['in'] or 0) .. ' bytes' })
    end
    local cw, ch = 300, 34 + table.getn(rows) * 18
    local top = g.ln.fr[1]
    local x0, y0 = -cw - 14, math.min(g.h - ch, top - 6)
    Bar(s, s.cardBack, x0, y0, cw, ch, 'eb04080a')
    local cx = g.GX + (i - 0.5) * g.bw
    Bar(s, s.cardLine, cx - 0.6, top - 4, 1.2, g.ln.pg[1] + g.ln.pg[2] - top + 8, 'd9ffffff')
    local px, left, ptop = s.px, s.panel.Left(), s.panel.Top()
    local function Put(t, x, y, size, value)
        SetText(t, value)
        t.Left:Set(left + math.floor(x * px))
        t.Top:Set(ptop + math.floor((y - size * 1.14) * px))
    end
    Put(s.card[1][1], x0 + 14, y0 + 22, 14, 'Sample ' .. (b.beat or b.tick or ''))
    SetText(s.card[1][2], '')
    for j = 1, 8 do
        local row = rows[j]
        local y = y0 + 44 + (j - 1) * 18
        Put(s.card[j + 1][1], x0 + 14, y, 12, row and row[1] or '')
        Put(s.card[j + 1][2], x0 + 118, y, 12.5, row and row[2] or '')
    end
end

local function DrawSamples(s)
    local g, hist = s.g, s.hist
    if not g or not s.panel then
        return
    end
    local n = table.getn(hist)
    local last = hist[n]
    if not last then
        return
    end
    local ten = LastTen(hist)
    local sum, worst = 0, 0
    for _, b in ten do
        sum = sum + b.fa
        worst = math.max(worst, b.fm)
    end
    local mean = sum / table.getn(ten)
    local fps = mean > 0 and math.floor(1000 / mean + 0.5) or 0
    local by, bh = g.ln.bt[1], g.ln.bt[2]
    local first = kBeats - n -- samples fill from the right
    -- no other player (a game against the AI): every beat is used at once, so none in hand is no wait
    local alone = g.P and next(last.ping or {}) == nil
    local waitAt, waitRun = nil, 0
    for i = 1, kBeats do
        local b = hist[i - first]
        local x = g.GX + (i - 1) * g.bw
        local bar, cap, dot = s.bars[i], s.caps[i], s.dots[i]
        if not b then
            Hide(bar) Hide(cap) Hide(dot)
        elseif g.P then
            if b.stall then
                Bar(s, bar, x, by, g.bw + 0.3, bh, '4dff5a4a')
                Bar(s, cap, x, by, g.bw + 0.3, 2.5, 'ffff5a4a')
                if not waitAt or (hist[i - first - 1] and not hist[i - first - 1].stall) then
                    waitAt, waitRun = i, 0
                end
                waitRun = waitRun + 1
            else
                local v = math.max(0.25, math.min(6, b.ready or 0)) / 6 * bh
                local color = (alone or (b.ready or 0) >= 2) and K.ok or K.warn
                Bar(s, bar, x, by + bh - v, g.bw - 1, v, 'cc' .. color)
                Hide(cap)
            end
            if (b.res or 0) > 0 and g.L > 1 then
                local r = 1.3 + math.min(3, b.res) * 0.5
                Bar(s, dot, x + g.bw / 2 - r, by + 5 - r, r * 2, r * 2, 'ff' .. K.res)
            else
                Hide(dot)
            end
        else
            local z = by + bh - 2 / 8 * bh
            local function Y(v) return by + bh - (math.max(-2, math.min(6, v)) + 2) / 8 * bh end
            if b.view == 'none' then
                Bar(s, bar, x, by, g.bw + 0.3, bh, '4dff5a4a')
                Bar(s, cap, x, by, g.bw + 0.3, 2.5, 'ffff5a4a')
                if not waitAt or (hist[i - first - 1] and hist[i - first - 1].view ~= 'none') then
                    waitAt, waitRun = i, 0
                end
                waitRun = waitRun + 1
            else
                local v = Y(b.depth or 0)
                local color = b.view == 'late' and K.warn or b.view == 'made' and K.made or K.ok
                Bar(s, bar, x, math.min(v, z), g.bw - 1, math.max(1.5, math.abs(z - v)), 'cc' .. color)
                if b.catch then
                    Bar(s, cap, x, by + bh - 3, g.bw + 0.3, 3, 'ff' .. K.fast)
                else
                    Hide(cap)
                end
            end
            if (b.corr or 0) > 0 and g.L > 1 then
                local r = 1.4 + b.corr * 3
                local py, ph = g.ln.pg[1], g.ln.pg[2]
                Bar(s, dot, x + g.bw / 2 - r, py + ph - 6 - r, r * 2, r * 2, 'e6' .. K.res)
            else
                Hide(dot)
            end
        end
    end
    -- name the latest wait over its run of beats
    if waitAt and g.L > 1 then
        local tx = math.min(g.GX + g.GW - 200, math.max(g.GX + 4, g.GX + (waitAt - 1) * g.bw))
        local text = g.P and string.format('Waiting for %s  %.1f s', NameOf(s, hist[waitAt - first].who), waitRun * kTick)
            or string.format('No view from the server  %.1f s', waitRun * kTick)
        SetText(s.waitText, text)
        s.waitText.Left:Set(s.panel.Left() + math.floor(tx * s.px))
    else
        SetText(s.waitText, '')
    end
    local t = s.tot
    local pings = {}
    for _, ms in last.ping or {} do
        table.insert(pings, ms)
    end
    table.sort(pings)
    local np = table.getn(pings)
    local pingText = np > 0 and (math.floor(pings[1] + 0.5) .. '–' .. math.floor(pings[np] + 0.5) .. ' ms') or 'alone'
    if g.L == 1 then
        local speed = last.speed and (Signed(last.speed[1]) .. ' / ' .. Signed(last.speed[2])) or '+0'
        SetText(s.line1b, fps .. ' FPS  ·  ' .. (g.P and (alone and 'no other players' or ('ping ' .. pingText)) or
            ('round trip ' .. (last.rtt and (math.floor(last.rtt + 0.5) .. ' ms') or '-'))) ..
            ((g.P and not alone) and ('  ·  speed ' .. speed) or ''))
        if g.P and last.stall then
            SetText(s.line2, string.format('Waiting for %s  ·  %.1f s  ·  no beats in hand', NameOf(s, last.who),
                Run(hist, function(b) return b.stall end)), Argb(K.bad))
        elseif not g.P and last.view == 'none' then
            SetText(s.line2, string.format('No view from the server  ·  %.1f s  ·  the display waits',
                Run(hist, function(b) return b.view == 'none' end)), Argb(K.bad))
        elseif g.P then
            SetText(s.line2, (last.ready or 0) .. ' beats in hand  ·  ' .. t.stalls .. ' waits this game, ' ..
                string.format('%.1f', t.stallSeconds) .. ' s in all', Argb('dfe9eb'))
        else
            SetText(s.line2, string.format('buffer %.1f of %d  ·  %d late, %d made up', math.max(0, last.depth or 0),
                last.target or 0, s.server and s.server.buffer and s.server.buffer.late or 0,
                s.server and s.server.buffer and s.server.buffer.madeUp or 0), Argb('dfe9eb'))
        end
        return
    end
    -- frame lane
    local fy, fh = g.ln.fr[1], g.ln.fr[2]
    local values, sims = {}, {}
    for i = 1, kBeats do
        local b = hist[i - first]
        local bar = s.frameBars[i]
        if b then
            local v = math.min(1, b.fm / 25) * fh
            Bar(s, bar, g.GX + (i - 1) * g.bw, fy + fh - v, g.bw - 1, v, b.fm > 16.7 and ('4d' .. K.warn) or ('4d' .. K.good))
            table.insert(values, b.fa)
            table.insert(sims, b.sim or 0)
        else
            Hide(bar)
        end
    end
    FpsMeter.DrawLine(s.framePlot, values, 'ff' .. K.good, 25)
    if s.simPlot then
        FpsMeter.DrawLine(s.simPlot, sims, Argb(s.T.core, 0.9), 25)
    end
    -- ping or round-trip lane
    if g.P then
        local seen = {}
        for index, c in s.clients or {} do
            if c.client ~= s.localClient and not c.ejecting then
                seen[c.client] = true
                local plot = s.pingPlots[c.client]
                if not plot then
                    plot = FpsMeter.NewPlot(s.panel, s.pingArea, kBeats, (c.client == last.who and 1.6 or 1.1) * 0.8)
                    s.pingPlots[c.client] = plot
                end
                local line = {}
                for j = 1, n do
                    table.insert(line, hist[j].ping and hist[j].ping[c.client] or 0)
                end
                FpsMeter.DrawLine(plot, line, 'd9' .. PeerColor(c.name, index), 600)
            end
        end
    else
        local line = {}
        for j = 1, n do
            table.insert(line, hist[j].rtt or 0)
        end
        FpsMeter.DrawLine(s.pingPlots[0], line, 'ff' .. s.T.core, 300)
    end
    SetText(s.laneValue.fr, fps .. ' FPS', Argb(fps >= 60 and K.good or K.warn))
    if g.P then
        SetText(s.laneValue.bt, last.stall and 'waiting' or ((last.ready or 0) .. ' ready'),
            Argb(last.stall and K.bad or (alone or (last.ready or 0) >= 2) and K.text or K.warn))
        SetText(s.laneValue.pg, pingText, Argb(PingColor(pings[np])))
    else
        SetText(s.laneValue.bt, last.view == 'none' and 'empty' or string.format('%.1f of %d', last.depth or 0,
            last.target or 0), Argb(last.view == 'none' and K.bad or (last.depth or 0) < 1 and K.warn or K.text))
        SetText(s.laneValue.pg, last.rtt and (math.floor(last.rtt + 0.5) .. ' ms') or '-', Argb(PingColor(last.rtt)))
    end
    -- read-out
    local rows = s.rows
    local white = Argb(K.text)
    SetText(rows[1][1], string.format('%d  ·  %.1f ms, worst %.1f ms', fps, mean, worst), white)
    local perSecond = function(key)
        local total = 0
        for _, b in ten do total = total + (b[key] or 0) end
        return total / (table.getn(ten) * kTick)
    end
    if g.P then
        SetText(rows[1][2], np > 0 and string.format('%d / %d / %d ms', math.floor(pings[1] + 0.5),
            math.floor(Median(pings) + 0.5), math.floor(pings[np] + 0.5)) or 'no other players', white)
        local sp = last.speed or { 0, 0, 0 }
        SetText(rows[2][1], alone and string.format('%.1f ms', last.sim or 0) or string.format(
            '%.1f ms  ·  speed %s/%s  ·  top %s', last.sim or 0, Signed(sp[1]), Signed(sp[2]), Signed(sp[3])), white)
        SetText(rows[2][2], string.format('in %d  ·  out %d packets/s', math.floor(perSecond('received') + 0.5),
            math.floor(perSecond('sent') + 0.5)), white)
        SetText(rows[3][1], string.format('%d ready  ·  %d on the way  ·  %d queued', last.stall and 0 or last.ready or 0,
            last.pending or 0, last.queued or 0), white)
        local loss = 0
        for _, peer in (s.links and s.links.peers) or {} do
            loss = math.max(loss, peer.loss or 0)
        end
        SetText(rows[3][2], string.format('%.1f %%  ·  %d resends  ·  %d copies /s', loss, math.floor(perSecond('res') + 0.5),
            math.floor(perSecond('cop') + 0.5)), white)
        if last.stall then
            SetText(rows[4][1], string.format('%s  ·  %.1f s so far', NameOf(s, last.who),
                Run(hist, function(b) return b.stall end)), Argb(K.bad))
        else
            SetText(rows[4][1], 'nobody', Argb(K.good))
        end
        SetText(rows[5][1], string.format('%d this game, %.1f s in all', t.stalls, t.stallSeconds) ..
            (t.lastAt and ('  ·  last at ' .. Clock(t.lastAt) .. ' for ' .. NameOf(s, t.who)) or ''), white)
    else
        local info = s.server or {}
        local buffer, predict = info.buffer or {}, info.predict or {}
        local lo, hi = nil, nil
        for _, b in ten do
            if b.rtt then
                lo, hi = math.min(lo or b.rtt, b.rtt), math.max(hi or b.rtt, b.rtt)
            end
        end
        SetText(rows[1][2], last.rtt and string.format('%d ms  ·  jitter %d ms', math.floor(last.rtt + 0.5),
            math.floor((hi or 0) - (lo or 0) + 0.5)) or '-', white)
        SetText(rows[2][1], string.format('beat %d  ·  %s', last.tick or 0, Clock(last.time)), white)
        SetText(rows[2][2], string.format('in %.1f kB/s  ·  %d views', perSecond('in') / 1000, info.views or 0), white)
        SetText(rows[3][1], (last.view == 'none' and 'empty' or string.format('%.1f beats', last.depth or 0)) ..
            ', target ' .. (buffer.target or 0) .. (buffer.adaptive and '  ·  adaptive' or ''), white)
        SetText(rows[3][2], string.format('%d views  ·  95 %% in %d ms', buffer.late or 0,
            math.floor((buffer.late95Ms or 0) + 0.5)), white)
        SetText(rows[4][1], string.format('%d made up  ·  %d missing (%.1f s waited)  ·  %d catch-ups', buffer.madeUp or 0,
            buffer.missing or 0, buffer.stallSeconds or 0, buffer.catchUps or 0),
            Argb(last.view == 'none' and K.bad or K.text))
        SetText(rows[5][1], (predict.on and 'on' or 'off') .. string.format('  ·  %d of %d orders moves  ·  %d answered',
            predict.moves or 0, predict.commands or 0, predict.answered or 0), white)
        local corrections = predict.corrections or 0
        SetText(rows[6][1], string.format('%d  ·  average %.2f, largest %.2f  ·  %d snaps', corrections,
            corrections > 0 and (predict.correctionSum or 0) / corrections or 0, predict.correctionMost or 0,
            predict.snaps or 0), white)
    end
    if g.L == 3 then
        if g.P then
            local i = 0
            local linkOf = {}
            for _, peer in (s.links and s.links.peers) or {} do
                linkOf[peer.login] = peer
            end
            for index, c in s.clients or {} do
                if c.client ~= s.localClient then
                    i = i + 1
                    local row = s.det[i]
                    if row then
                        local link = linkOf[c.name]
                        SetText(row.name, c.name, Argb(c.ejecting and 'ff7a6a' or (last.stall and last.who == c.client)
                            and K.red or K.text))
                        if c.ejecting then
                            SetText(row.ping, '') SetText(row.loss, '') SetText(row.res, '') SetText(row.ahead, '')
                            SetText(row.behind, '') SetText(row.speed, '')
                            SetText(row.path, 'Not connected: its seat no longer counts', Argb(s.T.soft))
                        else
                            SetText(row.ping, math.floor(c.ping + 0.5) .. ' ms', Argb(PingColor(c.ping)))
                            local loss = link and link.loss or -1
                            SetText(row.loss, loss >= 0 and string.format(loss < 1 and '%.2f %%' or '%.1f %%', loss) or '-',
                                Argb(loss < 1 and K.ok or loss < 3 and K.warn or K.bad))
                            SetText(row.res, link and tostring(link.resends or 0) or '-', white)
                            SetText(row.ahead, tostring(c.data), Argb(c.data >= 2 and K.text or c.data == 1 and K.warn or K.bad))
                            SetText(row.behind, tostring(c.behind), white)
                            SetText(row.speed, Signed(c.maxSpeed), white)
                            local path = link and link.path or ''
                            SetText(row.path, path == 'relayed' and 'Relayed' or path == 'direct' and 'Direct' or '-',
                                Argb(path == 'relayed' and K.warn or K.text))
                        end
                    end
                end
            end
        else
            local info = s.server or {}
            local lanes = info.lanes or {}
            local total, most = 0, 1
            for _, lane in lanes do
                total = total + (lane.perSecond or 0)
                most = math.max(most, lane.perSecond or 0)
            end
            local predict = info.predict or {}
            local shown = math.max(1, predict.shown or 0)
            local own = { { 'Orders sent', predict.commands or 0 }, { 'Moves predicted', predict.moves or 0 },
                { 'Answered', predict.answered or 0 }, { 'Refused or dropped', predict.refused or 0 },
                { 'Shown ahead of the beat', math.floor((predict.led or 0) / shown * 100 + 0.5) .. ' %' },
                { 'Shown past the newest view', math.floor((predict.past or 0) / shown * 100 + 0.5) .. ' %' },
                { 'Corrections', predict.corrections or 0 }, { 'Snaps', predict.snaps or 0 } }
            for i, row in s.det do
                local lane = lanes[i]
                local all = i == table.getn(s.det)
                local rate = all and total or (lane and lane.perSecond or 0)
                SetText(row.name, all and 'All lanes' or (lane and lane.name or ''))
                SetText(row.rate, string.format('%.1f', rate / 1000))
                SetText(row.share, (not all and total > 0) and (math.floor(rate / total * 100 + 0.5) .. ' %') or '')
                if not all then
                    local y = g.dy + 26 + (i - 1) * 20 + 14
                    Bar(s, s.laneBars[i], g.X + 160, y - 9, math.max(1, rate / most * 90), 9, Argb(s.T.glow, 0.7))
                else
                    Hide(s.laneBars[i])
                end
                SetText(row.key, own[i] and own[i][1] or '')
                SetText(row.value, own[i] and tostring(own[i][2]) or '')
            end
        end
    end
    Card(s, g)
end

-- Sends each sheet whose bars changed to the engine: the shown bars, five values each, in the order they were made.
local function FlushSheets(s)
    for _, sheet in s.sheets or {} do
        if sheet.dirty then
            sheet.dirty = false
            local flat, n = sheet.flat, 0
            for _, v in sheet.bars do
                if v.h > 0 then
                    flat[n + 1], flat[n + 2], flat[n + 3], flat[n + 4], flat[n + 5] = v.x, v.y, v.w, v.h, v.color
                    n = n + 5
                end
            end
            for k = n + 1, sheet.flatN do
                flat[k] = nil
            end
            sheet.flatN = n
            sheet:SetBars(flat)
        end
    end
end

local function Draw(s)
    DrawSamples(s)
    FlushSheets(s)
end

-- ---------------------------------------------------------------------------------------------------------------------
-- The level, the samples and the panel over time

local function Rows3(s, mode)
    if mode == 'server' then
        return 8
    end
    local rows = 0
    for _, c in s.clients or {} do
        if c.client ~= s.localClient then
            rows = rows + 1
        end
    end
    return math.max(1, rows)
end

local function Tick(s)
    local quick = Graph(true)
    local level = math.max(0, math.min(3, quick.level or 0))
    if level == 0 then
        if s.panel then
            Destroy(s)
        end
        s.level = 0
        s.hist, s.lastBeat, s.lastServer, s.lastLinks = {}, nil, nil, nil
        return
    end
    s.level = level
    local info = Graph(false)
    if info.mode == 'none' then
        return
    end
    if not s.hover then
        TakeSample(s, info)
    end
    local rows3 = level == 3 and Rows3(s, info.mode) or 0
    local key = level .. '|' .. info.mode .. '|' .. rows3 .. '|' .. Glass.Px()
    if s.built ~= key then
        Build(s, level, info.mode, rows3)
        DrawApart(s)
        s.built = key
    end
    Draw(s)
end

--- Starts the graph for this game: it shows while net_Graph is 1 to 3.
function Start()
    if state then
        return
    end
    local frame = GetFrame(0)
    local ticker = Group(frame)
    ticker:DisableHitTest()
    ticker.Left:Set(frame.Left)
    ticker.Top:Set(frame.Top)
    ticker.Width:Set(0)
    ticker.Height:Set(0)
    local s = { ticker = ticker, level = 0, hist = {}, frames = { count = 0, sum = 0, worst = 0 }, since = 0,
        tot = { stalls = 0, stallSeconds = 0, res = 0 } }
    s.Draw = function() Draw(s) end
    state = s
    ticker:SetNeedsFrameUpdate(true)
    ticker.OnFrame = function(self, delta)
        local f = s.frames
        f.count, f.sum, f.worst = f.count + 1, f.sum + delta, math.max(f.worst, delta)
        s.since = s.since + delta
        if s.since >= kTick then
            s.since = math.min(s.since - kTick, kTick)
            local ok, why = pcall(Tick, s)
            if not ok then
                WARN('net graph: ' .. tostring(why))
                ConExecute('net_Graph 0')
            end
        end
    end
    ticker.OnDestroy = function(self)
        Destroy(s)
        if state == s then
            state = false
        end
    end
end

--- The graph now (tests): its level, its samples and its panel, or false.
function Current()
    return state
end
