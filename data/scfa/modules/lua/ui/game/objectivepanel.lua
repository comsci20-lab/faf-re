-- Remastered UI look (Options > Interface): a mission's objectives in the corner of the battle as the design draws them
-- (windows.js objectives()): a line with the time and the units, and under it the objectives as a list, each with its
-- sign, its name and how far it is, instead of FAF's row of signs whose names showed only under the mouse. The signs,
-- what a click on one does and the squads a mission lets the player send stay FAF's (/lua/ui/game/objectives2.lua);
-- this puts them in place and draws around them. The objectives hook calls it.

local Bitmap = import('/lua/maui/bitmap.lua').Bitmap
local Group = import('/lua/maui/group.lua').Group
local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local UIUtil = import('/lua/ui/uiutil.lua')
local Anim = import('/scfa/modules/lua/ui/launcher/anim.lua')
local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')
local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')
local Mission = import('/scfa/modules/lua/ui/game/missionglass.lua')
local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')

local P = Vector.Parts
local Argb = Glass.Argb

-- design pixels
local kWide = 332
local kRight, kTop = 28, 16 -- from the screen's edges: the arrow that puts the panel away is at its right
local kInfo = 40
local kGap = 8
local kHead = 40
local kSquad = 48
--- A row's height, its sign, the baselines of its name and its state, by how much room there is.
local kRows = {
    { h = 56, sign = 42, name = 23, state = 42, size = 15, small = 13.5 },
    { h = 46, sign = 36, name = 19, state = 36, size = 14.5, small = 13 },
    { h = 38, sign = 30, name = 16, state = 31, size = 13.5, small = 12 },
}
--- The part of the screen's height the rows may take before they get smaller.
local kShare = 0.42

local function Skin()
    return Frame.Faction(UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName() or 'uef')
end

--- FAF's signs of the objectives in the order shown: the primary ones first, in each kind the oldest first.
function Order(items)
    local rank = { primary = 1, secondary = 2, bonus = 3 }
    local list = {}
    for tag, item in items do
        if item then
            table.insert(list, { tag = tag, item = item, rank = rank[item.data.type] or 4,
                start = tonumber(item.data.StartTime) or 0 })
        end
    end
    table.sort(list, function(a, b)
        if a.rank ~= b.rank then
            return a.rank < b.rank
        elseif a.start ~= b.start then
            return a.start < b.start
        end
        return tostring(a.tag) < tostring(b.tag)
    end)
    return list
end

--- The row size for `count` objectives on a screen `height` design pixels high.
function RowFor(count, height)
    for _, row in kRows do
        if count * row.h <= height * kShare then
            return row
        end
    end
    return kRows[table.getn(kRows)]
end

local function Clear(control)
    if control and not IsDestroyed(control) then
        control:SetSolidColor('00000000')
    end
end

-- FAF's frames and brackets draw nothing here; its layout gives them their pictures back in the original look.
local function Blank(controls)
    local bg = controls.bg
    for _, part in { bg.bracketTop, bg.bracketBottom, bg.bracketStretch, controls.timeIcon, controls.unitIcon } do
        Clear(part)
    end
    for _, container in { controls.infoContainer, controls.objectiveContainer, controls.squadContainer } do
        Clear(container.LeftBG)
        Clear(container.RightBG)
        Clear(container.StretchBG)
    end
end

-- A box `w` x `h` at the top left of `group` with the glass behind it.
local function Box(canvas, list, w, h)
    canvas.Glass(w, h, 9)
    canvas.Picture(list, -14, -10, w + 28, h + 20, 1, 'objbox', function()
        local d = P.Box(0, 0, w, h, 9)
        return P.Glass(d, 0.92) .. '<path d="' .. d .. '" fill="#05090b" opacity=".35"/>' .. P.Tube(canvas.T, d, 1.4, 0.9) ..
            (h > 80 and P.Bracket(canvas.T, -7, 12, h - 24, -1, 9) or '')
    end)
end

local function Fit(control, text, wide)
    control:SetText(text)
    while control.Width() > wide and STR_Utf8Len(text) > 1 do
        text = STR_Utf8SubString(text, 1, STR_Utf8Len(text) - 1)
        control:SetText(text .. '..')
    end
end

-- The parts of one objective's row, on FAF's sign of it.
local function Row(item, row, skin)
    local px = Glass.Px()
    local canvas = Glass.Canvas(item, skin)
    local w = kWide - 12
    item.scfaRow = { size = row, parts = {}, px = px, skin = skin }
    local parts = item.scfaRow.parts
    if item.timer then -- its time stands in the row
        item.timer:Destroy()
        item.timer = nil
    end
    Clear(item.bg)
    Clear(item.bgRing)
    item.Width:Set(math.floor(w * px))
    item.Height:Set(math.floor(row.h * px))
    local lit = canvas.Solid(parts, 0, 0, w, row.h, 1, Argb(canvas.T.glow, 0.1))
    lit:Hide()
    item.scfaRow.lit = lit
    local kind = Mission.Kinds[item.data.type] and item.data.type or 'primary'
    local sx, sy = 8, (row.h - row.sign) / 2
    canvas.Picture(parts, sx - 1, sy - 1, row.sign + 2, row.sign + 2, 3, 'objplate' .. kind, function()
        return '<path d="' .. P.Box(sx, sy, row.sign, row.sign, row.sign * 0.15) .. '" fill="#0b1316" stroke="#' ..
            Mission.Kinds[kind].color .. '" stroke-width="1.6"/>'
    end)
    local inset = row.sign * 0.09
    canvas.Pin(item.icon, sx + inset, sy + inset, row.sign - 2 * inset, row.sign - 2 * inset)
    canvas.Depth(item.icon, 4)
    canvas.Depth(item.icon.flash, 5)
    local tx = sx + row.sign + 12
    item.scfaRow.name = canvas.Text(parts, tx, row.name, '', row.size, 'ffeef4f5', true)
    item.scfaRow.state = canvas.Text(parts, tx, row.state, '', row.small, Argb(canvas.T.soft))
    item.scfaRow.wide = (w - tx - 8) * px
    if not item.scfaHandle then
        item.scfaHandle = item.HandleEvent
        item.HandleEvent = function(self, event)
            local shown = self.scfaRow
            if shown and event.Type == 'MouseEnter' then
                shown.lit:Show()
            elseif shown and event.Type == 'MouseExit' then
                shown.lit:Hide()
            end
            return self.scfaHandle(self, event)
        end
    end
end

local function Unrow(item)
    if item.scfaRow then
        for _, part in item.scfaRow.parts do
            part:Destroy()
        end
        item.scfaRow = nil
    end
end

local function PaintRow(item)
    local shown = item.scfaRow
    local name = LOC(item.data.title) or ''
    local state, color = Mission.StatusOf(item.data)
    if name ~= shown.said then
        shown.said = name
        Fit(shown.name, name, shown.wide)
    end
    if state ~= shown.told then
        shown.told = state
        Fit(shown.state, state, shown.wide)
        shown.state:SetColor(color)
    end
end

-- A squad's button: FAF's, on a plate of the design's.
local function Squad(button, skin)
    if button.scfaPlate then
        return
    end
    button.scfaPlate = {}
    local px = Glass.Px()
    local canvas = Glass.Canvas(button, skin)
    Clear(button)
    button.Width:Set(math.floor(42 * px))
    button.Height:Set(math.floor(42 * px))
    canvas.Picture(button.scfaPlate, -1, -1, 44, 44, 0, 'objsquad', function()
        return '<path d="' .. P.Box(0, 0, 42, 42, 6) .. '" fill="#0b1316" stroke="#' .. canvas.T.glow .. '" stroke-width="1.6"/>'
    end)
    canvas.Pin(button.btn, 4, 4, 34, 34)
    canvas.Depth(button.btn, 2)
end

--- Puts FAF's controls into the design's panel, or updates it: called after each layout FAF does.
function Layout(controls)
    local bg = controls.bg
    local px, skin = Glass.Px(), Skin()
    local panel = bg.scfaPanel
    if panel and (panel.px ~= px or panel.skin ~= skin) then
        Remove(controls)
        panel = nil
    end
    Blank(controls)
    if not panel then
        panel = { px = px, skin = skin, infoParts = {}, parts = {} }
        bg.scfaPanel = panel
        local wide = math.floor(kWide * px)
        local info = Group(bg, 'mission time and units')
        panel.info = info
        info.Width:Set(wide)
        info.Height:Set(math.floor(kInfo * px))
        info.Left:Set(function() return bg.Right() - math.floor(kRight * px) - wide end)
        info.Top:Set(function() return bg.Top() + math.floor(kTop * px) end)
        info.Depth:Set(function() return bg.Depth() + 1 end)
        info:DisableHitTest()
        local canvas = Glass.Canvas(info, skin)
        Box(canvas, panel.infoParts, kWide, kInfo)
        for _, sign in { { 'clock', 14, 20 }, { 'tank', kWide - 38, 24 } } do
            local glyph, x, size = sign[1], sign[2], sign[3]
            canvas.Picture(panel.infoParts, x, (kInfo - size) / 2, size, size, 4, 'objglyph' .. glyph, function()
                return '<g transform="translate(' .. x .. ' ' .. (kInfo - size) / 2 .. ') scale(' .. size / 48 .. ')" color="#' ..
                    canvas.T.arrow .. '">' .. Vector.Glyphs[glyph] .. '</g>'
            end)
        end
        local list = Group(bg, 'mission objectives')
        panel.list = list
        list.Width:Set(wide)
        list.Left:Set(info.Left)
        list.Top:Set(function() return info.Bottom() + math.floor(kGap * px) end)
        list.Depth:Set(function() return bg.Depth() + 1 end)
        list:DisableHitTest()
        panel.canvas = Glass.Canvas(list, skin)
    end

    controls.infoContainer.Height:Set(panel.info.Height)
    controls.time.Left:Set(function() return panel.info.Left() + math.floor(44 * px) end)
    LayoutHelpers.AtVerticalCenterIn(controls.time, panel.info)
    controls.time.Depth:Set(function() return panel.info.Depth() + 5 end)
    controls.units.Left:Set(function() return panel.info.Right() - math.floor(46 * px) - controls.units.Width() end)
    LayoutHelpers.AtVerticalCenterIn(controls.units, panel.info)
    controls.units.Depth:Set(function() return panel.info.Depth() + 5 end)

    local order = Order(controls.objItems or {})
    local count = table.getn(order)
    local squads = {}
    for id, button in controls.squads or {} do
        if button then
            table.insert(squads, { id = id, button = button })
        end
    end
    table.sort(squads, function(a, b) return tostring(a.id) < tostring(b.id) end)
    local lines = math.ceil(table.getn(squads) / 6)
    local row = RowFor(count, GetFrame(0).Height() / px)
    local h = (count > 0 and kHead + 6 + count * row.h + 6 or 8) + lines * kSquad
    panel.empty = count == 0 and lines == 0
    local shape = h .. ':' .. count
    if panel.shape ~= shape and not panel.empty then
        panel.shape = shape
        local canvas, parts = panel.canvas, panel.parts
        canvas.Clear(parts)
        panel.list.Height:Set(math.floor(h * px))
        Box(canvas, parts, kWide, h)
        if count > 0 then
            canvas.Text(parts, 16, 26, LOC('<LOC tooltipui0058>Objectives'), 16, 'fff4fbfc', 'title')
            local more = canvas.Text(parts, kWide - 16, 26, LOC('<LOC scfa_obj_0012>Details'), 13.5, Argb(canvas.T.glow), true,
                'end')
            canvas.Picture(parts, 11, 34, kWide - 22, 3, 3, 'objhair', function()
                return P.Hair(canvas.T, 12, 35.5, kWide - 12, 35.5, 0.5)
            end)
            canvas.Area(parts, 6, 4, kWide - 12, 32, 6, function(event)
                if event.Type == 'MouseEnter' then
                    more:SetColor('ffffffff')
                elseif event.Type == 'MouseExit' then
                    more:SetColor(Argb(canvas.T.glow))
                elseif event.Type == 'ButtonPress' and event.Modifiers.Left then
                    import('/lua/ui/game/objectivedetail.lua').ToggleDisplay()
                    return true
                end
            end)._scfaLabel = 'mission log'
        end
    end
    for i, entry in order do
        local item, down = entry.item, kHead + 6 + (i - 1) * row.h
        if item.scfaRow and item.scfaRow.size ~= row then
            Unrow(item)
        end
        if not item.scfaRow then
            Row(item, row, skin)
            if not item.scfaSeen then
                item.scfaSeen = true
                Anim.PanelIn(item, 14) -- a new objective comes down into its place
            end
        end
        item.Left:Set(function() return panel.list.Left() + math.floor(6 * px) end)
        item.Right:Set(function() return item.Left() + item.Width() end)
        item.Top:Set(function() return panel.list.Top() + math.floor(down * px) end)
        item.Bottom:Set(function() return item.Top() + item.Height() end)
        item.Depth:Set(function() return panel.list.Depth() + 2 end)
        PaintRow(item)
    end
    local base = h - lines * kSquad
    for i, entry in squads do
        Squad(entry.button, skin)
        local x, y = 12 + math.mod(i - 1, 6) * 51, base + math.floor((i - 1) / 6) * kSquad
        entry.button.Left:Set(function() return panel.list.Left() + math.floor(x * px) end)
        entry.button.Top:Set(function() return panel.list.Top() + math.floor(y * px) end)
        entry.button.Depth:Set(function() return panel.list.Depth() + 2 end)
    end

    local tall = math.floor((kTop + kInfo) * px) + (panel.empty and 0 or math.floor((kGap + h) * px))
    bg.Height:Set(tall)
    bg.Width:Set(math.floor((kWide + kRight) * px))
    bg.bracketBottom.Top:Set(function() return bg.Top() + tall end)
    bg.bracketBottom.Height:Set(1)
    local avatars = import('/lua/ui/game/avatars.lua').controls.avatarGroup
    if avatars and not IsDestroyed(avatars) then
        avatars.Top:Set(function() return bg.Top() + tall + math.floor(24 * px) end)
    end
    Shown(controls)
end

--- After FAF showed the panel with all that is in it: what is lit only under the mouse and an empty list go again.
function Shown(controls)
    local panel = controls.bg.scfaPanel
    if not panel or controls.bg:IsHidden() then
        return
    end
    panel.list:SetHidden(panel.empty)
    for _, item in controls.objItems or {} do
        if item and item.scfaRow then
            item.scfaRow.lit:Hide()
        end
    end
end

--- Takes the design's parts away; FAF's signs are then as good as gone too, for the hook to make again.
function Remove(controls)
    local panel = controls.bg.scfaPanel
    if panel then
        panel.info:Destroy()
        panel.list:Destroy()
        controls.bg.scfaPanel = nil
    end
    for _, item in controls.objItems or {} do
        if item then
            Unrow(item)
        end
    end
    for _, button in controls.squads or {} do
        if button and button.scfaPlate then
            for _, part in button.scfaPlate do
                part:Destroy()
            end
            button.scfaPlate = nil
        end
    end
end
