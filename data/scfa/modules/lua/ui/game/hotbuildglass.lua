-- Remastered UI look (Options > Interface): the Hotbuild Sets window, as the design draws it (hotbuild.js). A set builds
-- its units with one key (hotbuildsets.lua): on the left the sets and what the player's faction gets on each press, on
-- the right the open set's name, key and action, a row a press for engineers and a row a layer and tech for factories,
-- a column a faction. Changes are kept in a copy until Save. The window moves by its title and resizes by its edges.

local Bitmap = import('/lua/maui/bitmap.lua').Bitmap
local Edit = import('/lua/maui/edit.lua').Edit
local Group = import('/lua/maui/group.lua').Group
local KeyMapper = import('/lua/keymap/keymapper.lua')
local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local UIUtil = import('/lua/ui/uiutil.lua')
local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')
local GlassWin = import('/scfa/modules/lua/ui/game/glasswin.lua')
local Sets = import('/scfa/modules/lua/ui/game/hotbuildsets.lua')
local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')
local Widgets = import('/scfa/modules/lua/ui/launcher/widgets.lua')

local P, Argb = Vector.Parts, Glass.Argb
local kUnits = 0.8 -- the design's pixels are screen pixels at UI scale 1.25
local kSize, kMin = { 1420, 944 }, { 1060, 640 }
local kPlace = 'scfa_hotbuild_glass'
local kTemplate = 'ffd24a'
local kOrdinals = { '1st', '2nd', '3rd', '4th' }
local kFactionNames = { uef = 'UEF', cybran = 'Cybran', aeon = 'Aeon', seraphim = 'Seraphim' }
local kFactionSigns = { uef = 0, aeon = 1, cybran = 2, seraphim = 3 } -- FAF's 0-based order
local current = false

--- The window on screen (tests), or false.
function Current()
    return current
end

-- The size to open with, in the design's pixels, and the saved place in units: what was kept, on this screen.
local function Place()
    local width, height = Widgets.FrameUnits()
    local saved = GetPreference(kPlace)
    saved = type(saved) == 'table' and tonumber(saved.width) and tonumber(saved.height) and saved or {}
    local w = math.min(saved.width or kSize[1], (width - 16) / kUnits)
    local h = math.min(saved.height or kSize[2], (height - 16) / kUnits)
    return math.max(kMin[1], math.floor(w)), math.max(kMin[2], math.floor(h)), tonumber(saved.left), tonumber(saved.top)
end

local function IconOf(cell)
    local path = '/icons/units/' .. tostring(type(cell) == 'table' and cell.icon or cell) .. '_icon.dds'
    return UIUtil.UIFile(path, true) or UIUtil.UIFile('/icons/units/default_icon.dds')
end

local function NameOf(cell)
    return type(cell) == 'table' and cell.name or Sets.NameOf(cell)
end

local function TechText(id)
    local tech = Sets.TechOf(id)
    return tech == 4 and LOC('<LOC scfa_hot_0003>Exp.') or 'T' .. tech
end

local function KeyText(key)
    if not key then
        return ''
    end
    local ok, text = pcall(function() return import('/lua/ui/dialogs/keybindings.lua').FormatKeyName(key) end)
    return ok and text or key
end

--- A window over this one that offers `groups` ({ { title, items = { { name, sub, cell, color } } } }) in two columns;
--- a click runs `onPick(item)` and closes it.
local function Pick(title, groups, onPick, foot)
    local win
    win = GlassWin.Open(GetFrame(0), 860, 760, title, { name = 'hotbuild pick' })
    win.Later(function()
        local T = win.canvas.T
        local rows = {}
        for _, group in groups do
            if group.items[1] then
                table.insert(rows, { h = 34, title = group.title })
                for i = 1, table.getn(group.items), 2 do
                    table.insert(rows, { h = 54, group.items[i], group.items[i + 1] })
                end
            end
        end
        local list = win.List(win.fixed, 40, 78, 780, 580, function(c, shown, row, y)
            if row.title then
                c.Text(shown, 58, y + 24, row.title, 14, Argb(T.glow), true)
                return
            end
            for i, item in ipairs(row) do
                local x, picked = 52 + (i - 1) * 378, item
                local tx = x + 12
                if item.cell then
                    local icon = Bitmap(c.panel)
                    icon:SetTexture(IconOf(item.cell))
                    icon:DisableHitTest()
                    c.Pin(icon, x + 6, y + 4, 42, 42)
                    c.Depth(icon, 8)
                    table.insert(shown, icon)
                    tx = x + 60
                end
                local lit = c.Solid(shown, x, y, 370, 50, 4, Argb(T.glow, 0.18))
                lit:Hide()
                win.Fit(c.Text(shown, tx, y + (item.sub and 23 or 31), '', 15, item.color or 'ffeef4f5', true), item.name,
                    x + 362 - tx)
                if item.sub then
                    c.Text(shown, tx, y + 41, item.sub, 12, Argb(T.soft))
                end
                c.Area(shown, x, y, 370, 50, 20, function(event)
                    if event.Type == 'MouseEnter' then
                        lit:Show()
                    elseif event.Type == 'MouseExit' then
                        lit:Hide()
                    elseif event.Type == 'ButtonPress' and event.Modifiers.Left then
                        win.Close(function() onPick(picked) end)
                        return true
                    end
                end)._scfaLabel = item.name
            end
        end)
        list.Set(rows)
        if foot then
            win.canvas.Button(win.fixed, 40, 684, 220, 46, foot, 18, function()
                win.Close(function() onPick(nil) end)
            end)
        end
        win.canvas.Button(win.fixed, 640, 684, 180, 46, LOC('<LOC _Cancel>Cancel'), 18, function() win.Cancel() end)
    end)
    return win
end

--- Opens the window. `o.onClosed()` runs when it goes. Returns it, or raises an error when it can't be drawn.
function Open(o)
    o = o or {}
    if current then
        current.win.Cancel()
    end
    local W0, H0, left, top = Place()
    local view = { sets = Sets.Sets(), at = 1, keys = {}, open = { e = true, Land = true, Air = true }, listen = false }
    for _, set in view.sets do
        view.keys[set.id] = Sets.KeyOf(set)
    end
    if not view.sets[1] then
        view.sets[1] = Sets.New(view.sets)
    end
    local mine = string.lower(tostring((UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName()) or 'uef'))
    if not kFactionNames[mine] then
        mine = 'uef'
    end

    local win
    local function StopListening()
        view.listen = false
        if view.catcher then
            view.catcher:AbandonKeyboardFocus()
            view.catcher:Destroy()
            view.catcher = nil
        end
    end
    win = GlassWin.Open(GetFrame(0), W0, H0, '<LOC scfa_hot_0004>Hotbuild Sets', { name = 'hotbuild sets', dim = '61020507',
        onCancel = function()
            current = false
            StopListening()
            local function Closed()
                if o.onClosed then
                    o.onClosed()
                end
            end
            if not view.changed then
                Closed()
                return
            end
            UIUtil.QuickDialog(GetFrame(0), '<LOC scfa_hot_0041>Save the changes to your hotbuild sets?', '<LOC _Yes>',
                function()
                    Sets.Save(view.sets, view.keys)
                    Closed()
                end, '<LOC _No>', Closed, nil, nil, true, { worldCover = true, enterButton = 1, escapeButton = 2 })
        end })
    view.win = win
    current = view
    local canvas, T = win.canvas, win.canvas.T
    local parts, rows = {}, {} -- everything but the title; the grid's contents
    local Paint, PaintGrid

    local function Set()
        return view.sets[view.at]
    end
    local function Changed()
        view.changed, view.saved = true, false
    end

    function view.PickSet(i)
        StopListening()
        view.at = i
        Paint()
    end
    function view.NewSet()
        table.insert(view.sets, Sets.New(view.sets))
        Changed()
        view.PickSet(table.getn(view.sets))
    end
    function view.DeleteSet()
        view.keys[Set().id] = nil
        table.remove(view.sets, view.at)
        if not view.sets[1] then
            view.sets[1] = Sets.New(view.sets)
        end
        Changed()
        view.PickSet(math.min(view.at, table.getn(view.sets)))
    end
    function view.Save()
        Sets.Save(view.sets, view.keys)
        view.changed, view.saved = false, true
        LOG('HOTBUILD SETS: ' .. table.getn(view.sets) .. ' saved')
        Paint()
    end
    function view.Fill(row)
        Sets.Fill(Set(), row)
        Changed()
        Paint()
    end
    function view.Put(row, faction, cell)
        local set = Set()
        set.rows[row] = set.rows[row] or {}
        set.rows[row][faction] = cell
        Changed()
        Paint()
    end

    -- The units and templates a cell can hold.
    function view.PickCell(row, faction)
        local groups = { { title = LOC('<LOC scfa_hot_0005>Templates'), items = {} } }
        for _, cell in Sets.Templates(row) do
            table.insert(groups[1].items, { name = cell.name, sub = LOC('<LOC scfa_hot_0006>template'), cell = cell,
                color = 'ff' .. kTemplate })
        end
        local tech
        for _, id in Sets.Choices(row, faction) do
            local of = TechText(id)
            if of ~= tech then
                tech = of
                table.insert(groups, { title = of, items = {} })
            end
            table.insert(groups[table.getn(groups)].items, { name = Sets.NameOf(id), sub = of .. '  ' .. id, cell = id })
        end
        return Pick(LOC('<LOC scfa_hot_0007>Pick a unit'), groups, function(item)
            view.Put(row, faction, item and item.cell or nil)
        end, LOC('<LOC scfa_hot_0008>Empty slot'))
    end

    -- The key actions a set can run with its press.
    function view.PickAction()
        local categoriesOf = import('/lua/keymap/keycategories.lua')
        local byCategory, groups = {}, {}
        for id, info in KeyMapper.GetKeyActions() do
            local category = info.category or 'none'
            if not string.find(category, 'hotbuilding', 1, true) and category ~= 'debug' and category ~= 'ai' then
                byCategory[category] = byCategory[category] or {}
                table.insert(byCategory[category], { name = KeyMapper.GetActionName(id), id = id })
            end
        end
        for _, category in categoriesOf.keyCategoryOrder do
            if byCategory[category] then
                table.sort(byCategory[category], function(a, b) return a.name < b.name end)
                table.insert(groups, { title = LOC(categoriesOf.keyCategories[category] or category),
                    items = byCategory[category] })
            end
        end
        return Pick(LOC('<LOC scfa_hot_0009>Pick an action'), groups, function(item)
            Set().action = item and item.id or nil
            Changed()
            Paint()
        end, LOC('<LOC scfa_hot_0010>No action'))
    end

    -- The next key, with Ctrl, Alt and Shift as held, becomes the set's; Esc leaves it as it was.
    function view.TakeKey(code, modifiers)
        local key = KeyMapper.GetKeyCodeLookup()[code]
        if not key or key == 'Ctrl' or key == 'Alt' or key == 'Shift' then
            return
        end
        if key ~= 'Esc' then
            local text = (modifiers.Ctrl and 'Ctrl-' or '') .. (modifiers.Alt and 'Alt-' or '') ..
                (modifiers.Shift and 'Shift-' or '') .. key
            for id, other in view.keys do -- one key, one set
                if other == text then
                    view.keys[id] = nil
                end
            end
            view.keys[Set().id] = text
            Changed()
        end
        StopListening()
        Paint()
    end
    function view.Listen()
        if view.listen then
            StopListening()
            Paint()
            return
        end
        view.listen = true
        local catcher = Group(win.panel)
        view.catcher = catcher
        LayoutHelpers.FillParent(catcher, win.panel)
        catcher:DisableHitTest()
        catcher:AcquireKeyboardFocus(false)
        catcher.HandleEvent = function(self, event)
            if event.Type == 'KeyDown' then
                view.TakeKey(event.RawKeyCode, event.Modifiers)
                return true
            end
            return false
        end
        Paint()
    end

    -- A box that lights under the mouse; `on` lights it for good.
    local function Box(c, list, x, y, w, h, label, onClick, on, dashed, color)
        local light = color or T.glow
        c.Picture(list, x - 1, y - 1, w + 2, h + 2, 5, 'hbbox', function()
            return '<path d="' .. P.Box(x, y, w, h, 6) .. '" fill="#' .. (on and light or '04080a') .. '" fill-opacity="' ..
                (on and '.2' or '.55') .. '" stroke="#' .. (on and T.core or color or T.dim) .. '" stroke-opacity="' ..
                (on and '.9' or '.5') .. '"' .. (dashed and ' stroke-dasharray="5 4"' or '') .. '/>'
        end)
        local lit = c.Solid(list, x + 1, y + 1, w - 2, h - 2, 6, Argb(light, 0.14))
        lit:Hide()
        local area = c.Area(list, x, y, w, h, 20, function(event)
            if event.Type == 'MouseEnter' then
                lit:Show()
            elseif event.Type == 'MouseExit' then
                lit:Hide()
            elseif event.Type == 'ButtonPress' then
                return onClick(event) ~= false
            end
        end)
        area._scfaLabel = label
        return area
    end

    local function Icon(c, list, cell, x, y, size, depth)
        c.Solid(list, x, y, size, size, depth, 'ff05080a')
        local icon = Bitmap(c.panel)
        icon:SetTexture(IconOf(cell))
        icon:DisableHitTest()
        c.Pin(icon, x, y, size, size)
        c.Depth(icon, depth + 1)
        table.insert(list, icon)
    end

    local grid = {} -- the columns and the scrolled area of the last Paint

    local function Cell(c, cell, row, faction, x, y, w, h)
        local color = Vector.Palette(faction).glow
        Box(c, rows, x, y, w, h, cell and NameOf(cell) or 'empty ' .. row .. ' ' .. faction, function(event)
            if event.Modifiers.Right then
                view.Put(row, faction, nil)
            else
                view.PickCell(row, faction)
            end
        end, false, not cell, color)
        if not cell then
            c.Text(rows, x + w / 2, y + h / 2 + 6, '+', 18, Argb(color, 0.5), false, 'middle')
            return
        end
        local size = h - 8
        Icon(c, rows, cell, x + 4, y + 4, size, 7)
        local tx, middle = x + size + 14, y + h / 2
        local room, two = x + w - 8 - tx, h >= 46
        local template = type(cell) == 'table'
        if room >= 40 then
            local sub = template and LOC('<LOC scfa_hot_0011>Template') or TechText(cell)
            local tech = c.Text(rows, tx, middle + (two and -6 or 5), '', 12, template and 'ff' .. kTemplate or
                Argb(color), true)
            win.Fit(tech, sub, room)
            if two then
                win.Fit(c.Text(rows, tx, middle + 14, '', 14, 'ffeef4f5', true), NameOf(cell), room)
            else -- a low cell has the name on the same line
                local after = tech.Width() / win.px + 8
                if room - after >= 40 then
                    win.Fit(c.Text(rows, tx + after, middle + 5, '', 13, 'ffeef4f5', true), NameOf(cell), room - after)
                end
            end
        end
    end

    local function Row(row, label, sub, y, h)
        local c, cells = grid.canvas, Set().rows[row] or {}
        c.Text(rows, grid.x, y + h / 2 - 2, label, 15, 'ffeef4f5', true)
        c.Text(rows, grid.x, y + h / 2 + 15, sub, 11.5, Argb(T.soft))
        local count = 0
        for i, faction in Sets.Factions do
            count = count + (cells[faction] and 1 or 0)
            Cell(c, cells[faction], row, faction, grid.first + (i - 1) * (grid.wide + 10), y, grid.wide, h - 8)
        end
        local fx, bh = grid.first + 4 * (grid.wide + 10), math.min(40, h - 14)
        if count > 0 and count < 4 then
            local which = row
            c.Button(rows, fx, y + (h - 8 - bh) / 2, 82, bh, LOC('<LOC scfa_hot_0012>Fill'), 15,
                function() view.Fill(which) end, { c = 7, inset = 5 })
        else
            c.Text(rows, fx + 41, y + (h - 8) / 2 + 5, count == 4 and LOC('<LOC scfa_hot_0013>Full') or
                LOC('<LOC scfa_hot_0012>Fill'), 13, Argb(T.dim), false, 'middle')
        end
    end

    local kSections = { { 'e', LOC('<LOC scfa_hot_0014>Engineers: one row per press'), {} } }
    for press = 1, Sets.kPresses do
        table.insert(kSections[1][3], { 'e' .. press, kOrdinals[press], LOC('<LOC scfa_hot_0015>press') })
    end
    for _, layer in Sets.Layers do
        local list = {}
        for _, tech in layer[2] do
            table.insert(list, { layer[1] .. tech, layer[1] .. (layer[1] == 'Gate' and '' or ' T' .. tech),
                LOC('<LOC scfa_hot_0016>factory') })
        end
        table.insert(kSections, { layer[1], layer[1] == 'Gate' and
            LOC('<LOC scfa_hot_0017>Quantum Gate: support commanders') or
            LOCF('<LOC scfa_hot_0018>%s layer: a row per factory tech', layer[1]), list })
    end

    function view.Fold(section)
        view.open[section] = not view.open[section]
        PaintGrid(true)
    end

    PaintGrid = function(keep)
        win.Later(function()
            canvas.Clear(rows)
            local c, count = grid.canvas, 0
            for _, section in kSections do
                count = count + (view.open[section[1]] and table.getn(section[3]) or 0)
            end
            -- open sections share the height there is; below 48 a row the grid scrolls
            local h = math.max(48, math.min(80, (grid.h - 30 * table.getn(kSections) - 6) / math.max(1, count)))
            local y = grid.y
            for _, section in kSections do
                local id, open, set = section[1], view.open[section[1]], 0
                for _, row in section[3] do
                    for _, faction in Sets.Factions do
                        set = set + ((Set().rows[row[1]] or {})[faction] and 1 or 0)
                    end
                end
                local all = table.getn(section[3]) * 4
                local top = y
                c.Picture(rows, grid.x, y + 5, 14, 14, 5, 'hbfold', function()
                    return '<path d="M' .. P.N(grid.x + 1) .. ' ' .. (open and P.N(top + 8) .. 'h11l-5.5 7z' or
                        P.N(top + 6) .. 'v11l7-5.5z') .. '" fill="#' .. T.glow .. '"/>'
                end)
                c.Text(rows, grid.x + 20, y + 17, section[2], 14, Argb(T.glow), true)
                if not open then
                    c.Text(rows, grid.right, y + 17, set > 0 and LOCF('<LOC scfa_hot_0019>%d of %d set', set, all) or
                        LOC('<LOC scfa_hot_0020>empty'), 12.5, Argb(set > 0 and T.soft or T.dim), false, 'end')
                end
                c.Area(rows, grid.x, y, grid.right - grid.x, 26, 20, function(event)
                    if event.Type == 'ButtonPress' and event.Modifiers.Left then
                        view.Fold(id)
                        return true
                    end
                end)._scfaLabel = 'section ' .. id
                y = y + 30
                if open then
                    for _, row in section[3] do
                        Row(row[1], row[2], row[3], y, h)
                        y = y + h
                    end
                end
            end
            grid.scroll:SetContentHeight(y - grid.y + 4, not keep)
        end)
    end

    local function PaintLeft(L, y0, bottom)
        local wide = 262
        canvas.Text(parts, L, y0 + 12, LOC('<LOC scfa_hot_0021>Sets'), 14, Argb(T.glow), true)
        local room = math.max(1, math.floor((bottom - y0 - 28 - 48 - 190) / 48))
        local count = table.getn(view.sets)
        local first = math.max(1, math.min(view.at - math.floor(room / 2), count - room + 1))
        local y = y0 + 28
        for i = first, math.min(count, first + room - 1) do
            local index, set = i, view.sets[i]
            local on = i == view.at
            Box(canvas, parts, L, y, wide, 40, set.name, function() view.PickSet(index) end, on)
            local key = canvas.Text(parts, L + wide - 12, y + 26, KeyText(view.keys[set.id]), 14, 'ffcfe6ea', true, 'end')
            local name = canvas.Text(parts, L + 14, y + 26, '', 15, on and 'fff4fbfc' or 'ffd6e4e7', on)
            win.Fit(name, set.name, wide - 34 - key.Width() / win.px)
            if on then
                view.rowName, view.rowRoom = name, wide - 34 - key.Width() / win.px
            end
            y = y + 48
        end
        Box(canvas, parts, L, y, wide, 38, 'new set', view.NewSet, false, true)
        canvas.Text(parts, L + wide / 2, y + 25, '+  ' .. LOC('<LOC scfa_hot_0002>New set'), 15, Argb(T.soft), true, 'middle')
        y = y + 74

        local gets = {}
        for press = 1, Sets.kPresses do
            local cell = (Set().rows['e' .. press] or {})[mine]
            if cell then
                table.insert(gets, cell)
            end
        end
        if bottom - y - 30 - 54 * math.max(1, table.getn(gets)) >= 140 then
            canvas.Text(parts, L, y, LOC('<LOC scfa_hot_0022>How it works'), 14, Argb(T.glow), true)
            y = win.Words(parts, L, y + 26, wide, LOC('<LOC scfa_hot_0023>Press the set\'s key to build its first row; ' ..
                'press it again for the next. Engineers use the presses; a factory builds the row of its layer and tech, ' ..
                'one unit a press. Right click empties a slot.'), 13.5, Argb(T.soft), 20, 6) + 24
        end
        local key = view.keys[Set().id]
        canvas.Text(parts, L, y, kFactionNames[mine] .. (key and ', ' .. KeyText(key) or ''), 14, Argb(T.glow), true)
        if not gets[1] then
            canvas.Text(parts, L, y + 28, LOC('<LOC scfa_hot_0024>Nothing for engineers yet'), 13.5, Argb(T.dim))
        end
        for i, cell in gets do
            local at = y + 14 + (i - 1) * 54
            if at + 48 <= bottom then
                canvas.Text(parts, L + 24, at + 30, i .. 'x', 15, 'ffcfe6ea', true, 'end')
                Icon(canvas, parts, cell, L + 34, at + 2, 44, 6)
                win.Fit(canvas.Text(parts, L + 88, at + 22, '', 14, type(cell) == 'table' and 'ff' .. kTemplate or 'ffeef4f5',
                    true), NameOf(cell), wide - 90)
                canvas.Text(parts, L + 88, at + 40, type(cell) == 'table' and LOC('<LOC scfa_hot_0006>template') or
                    TechText(cell) .. '  ' .. cell, 12, Argb(T.soft))
            end
        end
    end

    local function PaintSet(gx, y0, right)
        local set = Set()
        -- the name
        local nameWide = math.min(400, right - gx - 430)
        canvas.Text(parts, gx, y0 + 12, LOC('<LOC scfa_hot_0025>Name'), 13, Argb(T.soft))
        canvas.Picture(parts, gx + 51, y0 - 11, nameWide + 2, 36, 5, 'hbname', function()
            return '<path d="' .. P.Box(gx + 52, y0 - 10, nameWide, 34, 5) .. '" fill="#04080a" fill-opacity=".75" stroke="#' ..
                T.dim .. '" stroke-opacity=".7"/>'
        end)
        local edit = Edit(win.panel)
        view.edit = edit
        canvas.Pin(edit, gx + 64, y0 - 4, nameWide - 24, 22)
        canvas.Depth(edit, 22)
        edit:SetFont(UIUtil.bodyFont, 17 * kUnits)
        edit:SetForegroundColor('fff4fbfc')
        edit:SetBackgroundColor('00000000')
        edit:SetHighlightForegroundColor('ff05090b')
        edit:SetHighlightBackgroundColor(Argb(T.glow))
        edit:SetCaretColor(Argb(T.core))
        edit:ShowBackground(false)
        edit:SetDropShadow(false)
        edit:SetMaxChars(40)
        edit:SetText(set.name)
        edit.OnTextChanged = function(self, text)
            set.name = text
            Changed()
            if view.rowName and not IsDestroyed(view.rowName) then
                win.Fit(view.rowName, text, view.rowRoom)
            end
        end
        edit.OnEnterPressed = function(self)
            self:AbandonFocus()
            return true
        end
        edit.OnEscPressed = function(self)
            self:AbandonFocus()
            return true
        end
        table.insert(parts, edit)

        -- the key: click it, then press one
        local kx, key = gx + nameWide + 78, view.keys[set.id]
        canvas.Text(parts, kx, y0 + 12, LOC('<LOC scfa_hot_0026>Key'), 13, Argb(T.soft))
        local cap = canvas.Text(parts, 0, y0 + 14, view.listen and LOC('<LOC scfa_hot_0027>Press a key') or
            key and KeyText(key) or LOC('<LOC scfa_hot_0028>None'), 16, view.listen and Argb(T.core) or 'fff4fbfc', true, 'middle')
        local wide = math.max(52, cap.Width() / win.px + 26)
        cap.Left:Set(function() return win.panel.Left() + math.floor((kx + 38 + wide / 2) * win.px - cap.Width() / 2) end)
        Box(canvas, parts, kx + 38, y0 - 12, wide, 38, 'key', view.Listen, view.listen)
        local tx = kx + 50 + wide
        local taken = Sets.TakenBy(key, set)
        local words = view.listen and LOC('<LOC scfa_hot_0029>Esc keeps the old one') or
            taken and LOCF('<LOC scfa_hot_0030>Also %s: this set takes it over', taken) or
            key and LOC('<LOC scfa_hot_0031>Also listed in Key Bindings') or LOC('<LOC scfa_hot_0032>Click it, then press a key')
        win.Fit(canvas.Text(parts, tx, y0 + 12, '', 13, taken and not view.listen and 'ffffc07a' or Argb(T.soft)), words,
            right - tx)

        -- the action
        local ay, aw = y0 + 36, math.min(460, right - gx - 150)
        canvas.Text(parts, gx, ay + 20, LOC('<LOC scfa_hot_0033>Action'), 13, Argb(T.soft))
        Box(canvas, parts, gx + 52, ay, aw, 30, 'action', view.PickAction, false, not set.action)
        win.Fit(canvas.Text(parts, gx + 66, ay + 20, '', 14, set.action and 'ffeef4f5' or Argb(T.soft), set.action ~= nil),
            set.action and KeyMapper.GetActionName(set.action) or
            LOC('<LOC scfa_hot_0034>None: click to pick one that runs with each press'), aw - 28)
    end

    Paint = function(keep)
        win.Later(function()
            if win.closed then
                return
            end
            canvas.Clear(rows)
            canvas.Clear(parts)
            if grid.scroll then
                grid.scroll = nil
            end
            local W, H = win.W, win.H
            local L, right, y0, bottom = 40, W - 40, 84, H - 100
            PaintLeft(L, y0, bottom)
            local gx = L + 296
            canvas.Solid(parts, gx - 17, y0, 1, bottom - y0, 5, Argb(T.dim, 0.35))
            PaintSet(gx, y0, right)
            -- the factions over their columns
            grid.x, grid.right, grid.first = gx, right - 14, gx + 66
            grid.wide = (grid.right - grid.first - 82 - 4 * 10) / 4
            local top = y0 + 82
            for i, faction in Sets.Factions do
                local x, color = grid.first + (i - 1) * (grid.wide + 10), Vector.Palette(faction).glow
                canvas.Sign(parts, kFactionSigns[faction], Argb(color), x, top, 16, 6)
                canvas.Text(parts, x + 22, top + 14, kFactionNames[faction], 15, Argb(color), true)
                canvas.Solid(parts, x, top + 22, grid.wide, 2, 5, Argb(color, 0.55))
            end
            grid.y, grid.h = top + 30, bottom - 26 - (top + 30)
            grid.scroll = canvas.ScrollArea(parts, gx - 4, grid.y, right - gx + 8, grid.h, 3, { wheelStep = 96,
                consumeWheel = true, bar = { bx = right - 4, b0 = grid.y + 4, bh = grid.h - 8 } })
            grid.canvas = grid.scroll.canvas
            win.Fit(canvas.Text(parts, gx, bottom - 4, '', 13.5, Argb(T.soft)), LOC('<LOC scfa_hot_0035>Fill makes the ' ..
                'row for every faction from the one you set: the same role, each faction\'s own unit.'), right - gx - 170)
            canvas.Solid(parts, right - 134, bottom - 15, 12, 12, 6, 'ff' .. kTemplate)
            canvas.Text(parts, right, bottom - 4, LOC('<LOC scfa_hot_0036>a template'), 13.5, 'ff' .. kTemplate, false, 'end')

            local by, bw = H - 76, math.min(180, (W - 80 - 48) / 4)
            canvas.Button(parts, L, by, bw, 46, LOC('<LOC scfa_hot_0037>Delete set'), 17, view.DeleteSet,
                { rim = 'ff5a4a', color = 'ffffd2cb' })
            canvas.Button(parts, right - 2 * bw - 16, by, bw, 46, view.saved and LOC('<LOC scfa_hot_0038>Saved') or
                LOC('<LOC scfa_hot_0039>Save'), 17, view.Save)
            canvas.Button(parts, right - bw, by, bw, 46, LOC('<LOC _Close>Close'), 17, function() win.Cancel() end)
        end)
        PaintGrid(keep)
    end
    view.Paint = Paint
    local ok, why = pcall(Paint)
    if not ok then
        win.Cancel()
        error(why, 0)
    end

    -- moved by its title, resized by its edges; a window fitted to a small screen stays where it is
    local width, height = Widgets.FrameUnits()
    if W0 * kUnits + 24 <= width + 8 and H0 * kUnits + 24 <= height + 8 then
        local panel = win.panel
        if left and top then
            local Scale = LayoutHelpers.ScaleNumber
            panel.Left:Set(math.max(0, math.min(Scale(left), Scale(width) - panel.Width())))
            panel.Top:Set(math.max(0, math.min(Scale(top), Scale(height) - panel.Height())))
        end
        Widgets.Movable(panel, {
            header = function() return panel.Top() + 68 * win.px end,
            minWidth = kMin[1] * kUnits, minHeight = kMin[2] * kUnits,
            onPlace = function(_, _, newWidth, newHeight)
                local w, h = math.floor(newWidth / win.px + 0.5), math.floor(newHeight / win.px + 0.5)
                if w ~= win.W or h ~= win.H then
                    win.W, win.H = w, h
                    canvas.Clear(win.fixed)
                    win.Later(win.Top)
                    Paint(true)
                end
            end,
            onDone = function()
                SetPreference(kPlace, { width = win.W, height = win.H, left = LayoutHelpers.InvScaleNumber(panel.Left()),
                    top = LayoutHelpers.InvScaleNumber(panel.Top()) })
                SavePreferences()
            end,
        })
    end
    LOG('HOTBUILD SETS: open, ' .. table.getn(view.sets) .. ' sets')
    return view
end

--- Opens the window (Key Bindings' button), or closes it when it is open (its key). `onClosed()` runs when it goes.
function Show(onClosed)
    if current then
        current.win.Cancel()
        return
    end
    if not GlassWin.Available() or not SessionIsActive() then
        return
    end
    local ok, why = pcall(Open, { onClosed = onClosed })
    if not ok then
        WARN('HOTBUILD SETS: ' .. tostring(why))
    end
end
