-- Remastered UI look (Options > Interface): what the design's windows are made of, on a window `panel` laid out in
-- the design's pixels (1920 x 1080 = UI scale 1.25): vector pictures drawn by the engine at their pixel size
-- (ScfaUi_Svg through vector.lua), the game's texts placed by their baseline, and places that take the mouse. The
-- options window, the desync dialog and the other remastered dialogs build on it.

local Bitmap = import('/lua/maui/bitmap.lua').Bitmap
local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local UIUtil = import('/lua/ui/uiutil.lua')
local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')

local N = Vector.Parts.N
local kUnits = 0.8 -- the design's pixels are screen pixels at UI scale 1.25

-- The game's own title face, which the design gives titles, tabs and buttons, and from a text's baseline to its top
-- in font sizes, for it and for the body faces.
TitleFont = 'Zeroes Three'
local kRise, kTitleRise = 1.14, 0.92

--- Screen pixels per design pixel.
function Px()
    return kUnits * LayoutHelpers.GetPixelScaleFactor()
end

--- A faction's sign in `color` (the game's 'ffrrggbb'), `size` screen pixels square, as the design draws it (the sign's
--- shape filled with the player's colour): a texture path, or nil for a faction without the game's large sign
--- (`faction` is FAF's 1-based index into /lua/factions.lua).
--- FAF's /lua/ui/game/replay_timeline.lua calls this too (issue #712): keep its arguments and result.
function Sign(faction, color, size)
    local data = import('/lua/factions.lua').Factions[faction or 0]
    if not data or not data.Key then
        return nil
    end
    local file = '/textures/ui/common/faction_icon-lg/' .. string.lower(data.Key) .. '_ico.dds'
    if not DiskGetFileInfo(file) then
        return nil
    end
    size = math.max(4, math.floor(size or 16))
    local rgb = string.sub(color or 'ffffffff', -6)
    local s = size + 2
    return ScfaUi_Svg(s, s, { '<svg xmlns="http://www.w3.org/2000/svg" width="' .. s .. '" height="' .. s ..
        '"><mask id="m" mask-type="alpha"><image href="' .. file .. '" x="1" y="1" width="' .. size .. '" height="' ..
        size .. '"/></mask><rect x="1" y="1" width="' .. size .. '" height="' .. size .. '" fill="#' .. rgb ..
        '" mask="url(#m)"/></svg>' }) or nil
end

--- `rgb` with `alpha` (0 to 1) as the game's colour text.
function Argb(rgb, alpha)
    return string.format('%02x', math.floor(math.max(0, math.min(1, alpha or 1)) * 255 + 0.5)) .. rgb
end

--- Unhooks a text made in the skin's font (UIUtil.bodyFont and the others are lazy values) before it is destroyed:
--- its font stops listening, so the next skin change doesn't reach a destroyed text (and stop there).
function Detach(control)
    local font = control._font
    if type(font) == 'table' then
        for _, var in { font._family, font._pointsize } do
            if type(var) == 'table' then
                var.OnDirty = nil
            end
        end
    end
end

--- The parts for `panel` in faction `skin`'s light. `opts.wheel(event)` takes a mouse wheel turn that no area used.
-- Every place that takes the mouse, newest last, kept weakly (tests read where a window's buttons are; Areas()).
local areas = setmetatable({}, { __mode = 'v' })

--- The places that take the mouse that are still on screen: { control, label } (a button's or chip's label, else nil).
function Areas()
    local out = {}
    for _, b in areas do
        local ok, hidden = pcall(function() return b:IsHidden() end) -- a destroyed control fails here
        if ok and not hidden then
            table.insert(out, { b, rawget(b, '_scfaLabel') })
        end
    end
    return out
end

function Canvas(panel, skin, opts)
    opts = opts or {}
    local canvas = { panel = panel, skin = skin, T = Vector.Palette(skin) }
    local OnWheel = function(event)
        return opts.wheel and opts.wheel(event) or false
    end

    -- The world behind the window's glass is drawn blurred (backdrop.lua): a box w x h design pixels at the panel's
    -- top left with corners cut by `cut`, or frame `cut`'s glass (vector.lua GlassOf) when it is a name.
    canvas.Glass = function(w, h, cut)
        import('/scfa/modules/lua/ui/remaster/backdrop.lua').Add(panel, function()
            if type(cut) == 'string' then
                return Vector.GlassOf(cut, w, h)
            end
            return { { 0, 0, w, h, cut } }
        end)
    end

    local function Depth(control, d)
        control.Depth:Set(function() return panel.Depth() + d end)
    end

    local function Pin(control, x, y, w, h)
        local px = Px()
        local ox, oy = math.floor(x * px), math.floor(y * px)
        control.Left:Set(function() return panel.Left() + ox end)
        control.Top:Set(function() return panel.Top() + oy end)
        if w then
            control.Width:Set(math.max(1, math.floor((x + w) * px) - ox))
        end
        if h then
            control.Height:Set(math.max(1, math.floor((y + h) * px) - oy))
        end
    end

    -- A picture of the rectangle x, y, w, h (design pixels in the window) drawn from `body`, SVG in the window's
    -- design pixels; drawn again only when `key` or its pixel size changes.
    local function Picture(list, x, y, w, h, d, key, body)
        local px = Px()
        local b = Bitmap(panel)
        b:DisableHitTest()
        Pin(b, x, y, w, h)
        Depth(b, d)
        local ox, oy = math.floor(x * px), math.floor(y * px)
        local pw, ph = math.max(1, math.floor((x + w) * px) - ox), math.max(1, math.floor((y + h) * px) - oy)
        local path = Vector.Paint(skin, pw, ph, px, '<g transform="translate(' .. N(-ox / px) .. ' ' .. N(-oy / px) ..
            ')">' .. body() .. '</g>')
        if path then
            b:SetTexture(path)
        else
            b:SetSolidColor('00000000')
        end
        table.insert(list, b)
        return b
    end

    local function Solid(list, x, y, w, h, d, color)
        local b = Bitmap(panel)
        b:DisableHitTest()
        b:SetSolidColor(color)
        Pin(b, x, y, w, h)
        Depth(b, d)
        table.insert(list, b)
        return b
    end

    -- A text whose baseline is at x, y; `align` 'middle' or 'end' puts its middle or end there. `face` true: bold;
    -- 'title': the game's own title face, which the design gives the title, the tabs and the buttons.
    local function Text(list, x, y, text, size, color, face, align, d)
        local font = face == 'title' and TitleFont or (face and UIUtil.titleFont or UIUtil.bodyFont)
        -- the font's value, not the skin's lazy font: the canvas is drawn again on a look switch, and a linked text
        -- that is gone would stop the next skin change half way
        if type(font) ~= 'string' then
            font = font()
        end
        local t = UIUtil.CreateText(panel, text, size * kUnits, font)
        t:SetColor(color)
        t:DisableHitTest()
        Depth(t, d or 12)
        local px = Px()
        local ox = math.floor(x * px)
        -- the text control draws its baseline its font's ascent below its top: the top goes that far above the
        -- design's baseline (a fixed share of the size put texts of some faces a few pixels high)
        local baseline = math.floor(y * px + 0.5)
        local rise = size * (face == 'title' and kTitleRise or kRise) * px
        t.Top:Set(function()
            local ascent = t.FontAscent and t.FontAscent() or 0
            return panel.Top() + baseline - math.floor((ascent > 0 and ascent or rise) + 0.5)
        end)
        if align == 'middle' then
            t.Left:Set(function() return panel.Left() + ox - math.floor(t.Width() / 2) end)
        elseif align == 'end' then
            t.Left:Set(function() return panel.Left() + ox - t.Width() end)
        else
            t.Left:Set(function() return panel.Left() + ox end)
        end
        table.insert(list, t)
        return t
    end

    -- A place that takes the mouse: `on(event)` for its events.
    local function Area(list, x, y, w, h, d, on)
        local b = Bitmap(panel)
        b:SetSolidColor('00000000')
        Pin(b, x, y, w, h)
        Depth(b, d or 20)
        b.HandleEvent = function(self, event)
            local used = on(event, self)
            if not used and event.Type == 'WheelRotation' and OnWheel then
                return OnWheel(event)
            end
            return used or false
        end
        table.insert(list, b)
        table.insert(areas, b)
        return b
    end

    -- An army's faction sign (FAF's 0-based `faction`) in `color`, x, y, `size` square: the sign's shape in the
    -- colour as the design draws it, or the game's cut-out over a square of the colour for a faction without a
    -- large sign.
    local function SignAt(list, faction, color, x, y, size, d)
        local path = Sign((faction or 0) + 1, color, math.floor(size * Px() + 0.5))
        if path then
            local b = Bitmap(panel)
            b:SetTexture(path)
            b:DisableHitTest()
            Pin(b, x, y, size, size)
            Depth(b, d + 1)
            table.insert(list, b)
            return b
        end
        local back = Bitmap(panel)
        back:SetSolidColor(color or 'ffffffff')
        back:DisableHitTest()
        Pin(back, x, y, size, size)
        Depth(back, d)
        local sign = Bitmap(panel, UIUtil.UIFile(UIUtil.GetFactionIcon(faction or 0)))
        sign:DisableHitTest()
        Pin(sign, x, y, size, size)
        Depth(sign, d + 1)
        table.insert(list, back)
        table.insert(list, sign)
        return sign
    end

    local function Clear(list)
        for i = table.getn(list), 1, -1 do
            Detach(list[i])
            list[i]:Destroy()
            table.remove(list, i)
        end
    end

    -- A tab rail (metal.js options(), endscore.js esTabs()) across x .. x + w at height y: cells `tabw` wide centred on
    -- the rail, `labels` with `icons` (24 x 24 SVG strokes), the `open` one lit with the carriage under it. A click on
    -- another calls `onPick(index)`.
    local function Tabs(list, x, w, y, tabw, labels, icons, open, onPick)
        local T = canvas.T
        local P = Vector.Parts
        local count = table.getn(labels)
        local cx0 = x + w / 2
        local tx0 = cx0 - tabw * count / 2
        local ax = tx0 + (open - 1) * tabw + tabw / 2
        local function Cell(c)
            return 'M' .. N(c - tabw / 2 + 4) .. ' ' .. N(y + 1) .. 'H' .. N(c + tabw / 2 - 4) .. 'V' .. N(y + 43) .. 'H' ..
                N(c - tabw / 2 + 4) .. 'Z'
        end
        Picture(list, x - 4, y - 4, w + 8, 64, 6, 'tabs' .. open .. '|' .. count .. '|' .. tabw, function()
            local s = '<path d="' .. Cell(ax) .. '" fill="url(#ktab)"/><path d="M' .. N(ax - tabw / 2 + 4) .. ' ' ..
                N(y + 41.5) .. 'H' .. N(ax + tabw / 2 - 4) .. '" stroke="#' .. T.glow .. '" stroke-width="6" opacity=".55" ' ..
                'filter="blur(3.4)"/><path d="M' .. N(ax - tabw / 2 + 4) .. ' ' .. N(y + 42) .. 'H' .. N(ax + tabw / 2 - 4) ..
                '" stroke="#' .. T.core .. '" stroke-width="2"/>'
            for k = 1, count - 1 do
                s = s .. '<path d="M' .. N(tx0 + k * tabw) .. ' ' .. N(y + 12) .. 'V' .. N(y + 32) .. '" stroke="#' .. T.dim ..
                    '" opacity=".45"/>'
            end
            s = s .. '<rect x="' .. N(x) .. '" y="' .. N(y + 44) .. '" width="' .. N(w) .. '" height="5" fill="url(#ky)" ' ..
                'stroke="#020303"/><path d="M' .. N(x + 6) .. ' ' .. N(y + 51.5) .. 'H' .. N(x + w - 6) .. '" stroke="#' ..
                T.glow .. '" stroke-width="2" stroke-dasharray="1 7" opacity=".4"/>'
            s = s .. '<g transform="translate(' .. N(ax) .. ' ' .. N(y - 251) .. ')"><path d="M-44 300L-37 291H37L44 300' ..
                'L37 305H-37Z" fill="url(#ky)" stroke="#020303"/><path d="M-36.5 291.5H36.5" stroke="#a5b0b5" ' ..
                'stroke-width=".8"/><path d="M-27 296H27V299.5H-27Z" fill="#040505"/><rect x="-25" y="297" width="50" ' ..
                'height="1.6" fill="#' .. T.core .. '"/>' .. P.Bolt(-36, 298.5, 1.3) .. P.Bolt(36, 298.5, 1.3) .. '</g>'
            return s
        end)
        for i, label in labels do
            local index = i
            local cx = tx0 + (i - 1) * tabw + tabw / 2
            local on = i == open
            local t = Text(list, 0, y + 28, label, 19, on and 'ffffffff' or Argb(T.soft), 'title')
            local px = Px()
            local lw = t.Width() / px + 28
            local ox = math.floor((cx - lw / 2 + 28) * px)
            t.Left:Set(function() return panel.Left() + ox end)
            if icons and icons[i] then
                Picture(list, cx - lw / 2 - 2, y + 9, 24, 24, 11, 'tabicon' .. i .. (on and 'on' or ''), function()
                    return '<g transform="translate(' .. N(cx - lw / 2) .. ' ' .. N(y + 11) .. ') scale(.83)" fill="none" ' ..
                        'stroke="#' .. (on and T.core or T.soft) .. '" stroke-width="2">' .. icons[i] .. '</g>'
                end)
            end
            local lit = Picture(list, cx - tabw / 2, y - 1, tabw, 46, 7, 'tablit', function()
                return '<path d="' .. Cell(cx) .. '" fill="#' .. T.glow .. '" opacity=".2"/><path d="M' ..
                    N(cx - tabw / 2 + 4) .. ' ' .. N(y + 42) .. 'H' .. N(cx + tabw / 2 - 4) .. '" stroke="#' .. T.core ..
                    '" stroke-width="2" opacity=".6"/>'
            end)
            lit:Hide()
            Area(list, cx - tabw / 2, y - 3, tabw, 48, 20, function(event)
                if event.Type == 'MouseEnter' then
                    if not on and not panel:IsHidden() then lit:Show() end
                elseif event.Type == 'MouseExit' then
                    lit:Hide()
                elseif event.Type == 'ButtonPress' then
                    if not on and onPick then
                        onPick(index)
                    end
                    return true
                end
            end)
        end
    end

    -- A design button (metal.js hbtn: flat face, light ring) at x, y, w x h with `label` in the title face; lit while
    -- the mouse is on it, `onClick` on a left click. `rim` gives it another light (red for leaving).
    local function Button(list, x, y, w, h, label, size, onClick, o)
        o = o or {}
        local T = canvas.T
        local looks = {}
        for _, over in { false, true } do
            local lit = over
            looks[over and 2 or 1] = Picture(list, x - 14, y - 14, w + 28, h + 28, o.depth or 6, 'button' .. w .. 'x' .. h ..
                (o.rim or ''), function()
                return Vector.Parts.HButton(T, x, y, w, h, o.rim, lit, { c = o.c or 9, inset = o.inset or 7, flat = true })
            end)
        end
        looks[2]:Hide()
        local color = o.color or 'ffeef8fa'
        local text = Text(list, x + w / 2, y + h / 2 + size * 0.35, label, size, color, 'title', 'middle')
        local hit = Area(list, x, y, w, h, 20, function(event)
            -- a look shown while the panel is hidden would stay on screen (a control's hidden flag is its own)
            if event.Type == 'MouseEnter' and not panel:IsHidden() then
                looks[1]:Hide() looks[2]:Show() text:SetColor('ffffffff')
            elseif event.Type == 'MouseExit' then
                looks[2]:Hide()
                if not panel:IsHidden() then looks[1]:Show() end
                text:SetColor(color)
            elseif event.Type == 'ButtonPress' and event.Modifiers.Left then
                onClick()
                return true
            end
        end)
        hit._scfaLabel = label
        return text
    end

    -- A chip (endscore.js chip): a small flat toggle, lit when `on`.
    local function Chip(list, x, y, w, label, on, onClick)
        local T = canvas.T
        Picture(list, x - 1, y - 1, w + 2, 32, 6, 'chip' .. w .. (on and 'on' or ''), function()
            return '<path d="' .. Vector.Parts.Box(x, y, w, 30, 5) .. '" fill="#' .. (on and T.glow or '04080a') ..
                '" fill-opacity="' .. (on and '.24' or '.55') .. '" stroke="#' .. (on and T.core or T.dim) ..
                '" stroke-opacity="' .. (on and '.95' or '.6') .. '"/>'
        end)
        local text = Text(list, x + w / 2, y + 20, label, 14, on and 'ffffffff' or Argb(T.text), true, 'middle')
        local hit = Area(list, x, y, w, 30, 20, function(event)
            if event.Type == 'MouseEnter' and not on then
                text:SetColor('ffffffff')
            elseif event.Type == 'MouseExit' and not on then
                text:SetColor(Argb(T.text))
            elseif event.Type == 'ButtonPress' and event.Modifiers.Left then
                if onClick then onClick() end
                return true
            end
        end)
        hit._scfaLabel = label
    end

    canvas.Depth, canvas.Pin, canvas.Picture, canvas.Solid = Depth, Pin, Picture, Solid
    canvas.Tabs, canvas.Button, canvas.Chip = Tabs, Button, Chip
    canvas.Text, canvas.Area, canvas.Clear, canvas.Sign = Text, Area, Clear, SignAt
    return canvas
end
