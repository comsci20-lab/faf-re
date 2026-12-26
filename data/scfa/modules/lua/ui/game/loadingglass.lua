-- Remastered UI look (Options > Interface): the screen while a game loads, as the design draws it (windows.js loading()):
-- the map with who starts where, the players with their sides, a light that runs while the game works, and a hint. What
-- is loading comes from the engine (ScfaUi_LoadingInfo), so every way into a game has it. The gamemain hook opens it in
-- place of FAF's film; the game's own Lua state takes over at the end of the load and shows the same screen again
-- (`o.over`), which stays while other players still load and then fades into the battle.

local Bitmap = import('/lua/maui/bitmap.lua').Bitmap
local Group = import('/lua/maui/group.lua').Group
local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local LazyVar = import('/lua/lazyvar.lua')
local Prefs = import('/lua/user/prefs.lua')
local UIUtil = import('/lua/ui/uiutil.lua')
local Anim = import('/scfa/modules/lua/ui/launcher/anim.lua')
local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')
local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')
local UiScale = import('/scfa/modules/lua/ui/uiscale.lua')
local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')

local P = Vector.Parts
local kUnits = 0.8 -- the design's pixels are screen pixels at UI scale 1.25
local kWidth, kMap, kRow = 1000, 400, 32
local kGood = 'ff7ddc8a'
local kTipSeconds = 7
local kWaitSeconds = 1.5 -- with players still loading, the picture behind the window goes after this long
local kHoldSeconds = 0.6 -- the battle runs under the screen this long before it fades: its first frames are uneven
local current = false

--- The screen up now, or false.
function Current()
    return current
end

-- Whether the options keep the start places a secret until the players meet: random or balanced without "revealed".
local function SecretStarts(options)
    local spawn = options and options.TeamSpawn or 'fixed'
    return spawn ~= 'fixed' and not string.find(tostring(spawn), 'reveal', 1, true)
end

-- The name of the game's own mission on `map`: its map calls itself "X1CA_001", its operation file has the name.
local function MissionName(map)
    local _, _, folder, key = string.find(map or '', '^(.*/)([^/]+)%.scmap$')
    local file = key and folder .. key .. '_operation.lua'
    if not file or not DiskGetFileInfo(file) then
        return nil
    end
    local ok, operation = pcall(import, file)
    local name = ok and operation.operationData and operation.operationData.long_name
    -- "Operation: Dawn" is called Dawn, as on the Campaign page
    return name and (string.gsub(LOC(name), '^[^:]+:%s*', ''))
end

--- What the screen shows of `info` (ScfaUi_LoadingInfo's table, or nil): { title, kind, scenario, rows }, a row being
--- { name, color, faction (1-based, nil: random), team, army, human, known } with `known` false for a start place the
--- players don't know yet. In two teams the first team's rows come first; `columns` true then gives each its column.
function Model(info, colors)
    if not info then
        return { title = LOC('<LOC scfa_load_0001>Loading'), rows = {} }
    end
    local scenario = info.scenario
    local name = scenario and scenario.name and LOC(scenario.name) or LOC('<LOC scfa_load_0001>Loading')
    local model = { title = name, scenario = scenario, rows = {} }
    if info.replay then
        model.kind = LOC('<LOC scfa_load_0002>Replay')
    elseif info.saved then
        model.kind = LOC('<LOC scfa_load_0003>Saved game')
    elseif scenario and (scenario.type == 'campaign' or scenario.type == 'campaign_coop') then
        model.kind = LOC('<LOC scfa_load_0004>Mission')
        model.title = MissionName(scenario.map) or name
        return model -- its armies are the mission's own affair
    end
    local mine
    for index, army in info.armies or {} do
        if not army.Civilian then
            local row = { name = army.PlayerName or army.ArmyName or '', team = army.Team or 1, index = index,
                color = colors[army.PlayerColor or 0] or 'ffffffff', army = army.ArmyName, human = army.Human and true or false,
                faction = army.Faction, known = true }
            if not row.human and army.AIPersonality and row.name == '' then
                row.name = LOC('<LOC lobui_0432>AI')
            end
            table.insert(model.rows, row)
            if row.human and row.name == info.player then
                mine = row
            end
        end
    end
    local secret = not info.replay and SecretStarts(scenario and scenario.Options)
    local teams, count = {}, 0
    for _, row in model.rows do
        if secret then
            row.known = row == mine or (mine ~= nil and mine.team > 1 and row.team == mine.team)
        end
        if not teams[row.team] then
            count = count + 1
        end
        teams[row.team] = (teams[row.team] or 0) + 1
    end
    -- the list's order would tell the start places as well
    table.sort(model.rows, function(a, b)
        if a.team ~= b.team then
            return a.team < b.team
        elseif secret and a.name ~= b.name then
            return a.name < b.name
        end
        return a.index < b.index
    end)
    model.columns = count == 2 and not teams[1]
    return model
end

--- Where row `i` of the model stands: column 0 or 1 and its line from 0; and how many lines there are.
function Places(model)
    local places, lines = {}, 0
    local at = { 0, 0 }
    for i, row in model.rows do
        local column
        if model.columns then
            column = row.team == model.rows[1].team and 0 or 1
        else
            column = math.mod(i - 1, 2)
        end
        places[i] = { column, at[column + 1] }
        at[column + 1] = at[column + 1] + 1
        lines = math.max(lines, at[column + 1])
    end
    return places, lines
end

--- A start place as shares of the square map picture, which has a map that isn't square in its middle.
function OnMap(position, size)
    local w, h = size[1], size[2]
    local long = math.max(w, h)
    return (position[1] + (long - w) / 2) / long, (position[2] + (long - h) / 2) / long
end

-- The map's picture with a mark at each start place, in the square x, y, size.
local function Map(canvas, list, model, x, y, size)
    local scenario = model.scenario
    if not scenario or not scenario.map then
        return false
    end
    local preview = import('/lua/ui/controls/mappreview.lua').MapPreview(canvas.panel)
    canvas.Pin(preview, x, y, size, size)
    canvas.Depth(preview, 4)
    preview:DisableHitTest()
    table.insert(list, preview)
    if not (scenario.preview and scenario.preview ~= '' and preview:SetTexture(scenario.preview)) and
        not preview:SetTextureFromMap(scenario.map) then
        preview:Hide()
        return false
    end
    canvas.Picture(list, x - 6, y - 6, size + 12, size + 12, 5, 'ldmap', function()
        return P.Tube(canvas.T, P.Box(x - 1, y - 1, size + 2, size + 2, 4), 1.2, 0.8)
    end)
    if not scenario.size or table.getn(model.rows) == 0 then
        return true
    end
    local ok, starts = pcall(import('/lua/ui/maputil.lua').GetStartPositions, scenario)
    if not ok or not starts then
        return true
    end
    for _, row in model.rows do
        local position = row.known and row.army and starts[row.army]
        if position and position[1] then
            local u, v = OnMap(position, scenario.size)
            local sx, sy = x + u * size - 8, y + v * size - 8
            canvas.Solid(list, sx - 1.5, sy - 1.5, 19, 19, 6, 'ff020507')
            canvas.Solid(list, sx, sy, 16, 16, 7, row.color)
        end
    end
    return true
end

local function Build(o, screen)
    local model = Model(o.info, import('/lua/gamecolors.lua').GameColors.PlayerColors)
    local places, lines = Places(model)
    local factions = import('/lua/factions.lua').Factions
    local faction = factions[Prefs.GetFromCurrentProfile('LoadingFaction')] or factions[1]
    local skin = Frame.Faction(faction.DefaultSkin)
    local frame = GetFrame(0)

    local root = screen.root
    local bodyTop = 72
    local body = lines > 0 and kMap + 28 + lines * kRow or kMap + 8
    local H = bodyTop + body + 120
    local panel = Group(root, 'glass loading panel')
    LayoutHelpers.SetDimensions(panel, kWidth * kUnits, H * kUnits)
    LayoutHelpers.AtCenterIn(panel, frame)
    panel.Depth:Set(function() return root.Depth() + 5 end)
    screen.panel = panel
    Frame.Attach(panel, 'holo', skin, 0)
    local canvas = Glass.Canvas(panel, skin)
    local T, fixed = canvas.T, {}
    screen.canvas, screen.model = canvas, model

    local W, px = kWidth, Glass.Px()
    local title = canvas.Text(fixed, W / 2, 50, model.title, 28, 'fff4fbfc', 'title', 'middle')
    local half = title.Width() / px / 2 + 24
    canvas.Picture(fixed, 66, 32, W - 132, 18, 5, 'ldtitle', function()
        return P.HoloTitle(T, W / 2, 50 - 28 * 0.34, math.max(860, 2 * half + 130), half)
    end)
    if model.kind then
        canvas.Text(fixed, W / 2, 76, model.kind, 15, Glass.Argb(T.soft), true, 'middle')
        bodyTop = bodyTop + 14
    end

    local mapSize = model.kind and kMap - 14 or kMap
    if not Map(canvas, fixed, model, (W - mapSize) / 2, bodyTop, mapSize) then
        canvas.Sign(fixed, (Prefs.GetFromCurrentProfile('LoadingFaction') or 1) - 1, Glass.Argb(T.glow), W / 2 - 60,
            bodyTop + mapSize / 2 - 60, 120, 6)
    end

    local function Fit(control, text, wide)
        control:SetText(text)
        while control.Width() > wide * px and STR_Utf8Len(text) > 1 do
            text = STR_Utf8SubString(text, 1, STR_Utf8Len(text) - 1)
            control:SetText(text .. '..')
        end
    end

    local first = 72 + kMap + 36
    screen.states = {} -- by player name: the words at the end of the player's line
    for i, row in model.rows do
        local x, y = 50 + places[i][1] * 470, first + places[i][2] * kRow
        canvas.Solid(fixed, x, y - 14, 8, 20, 6, row.color)
        if row.faction and factions[row.faction] then
            canvas.Sign(fixed, row.faction - 1, Glass.Argb(T.glow), x + 18, y - 14, 19, 6)
        end
        Fit(canvas.Text(fixed, x + 46, y + 2, '', 16, 'ffeef4f5', true), row.name, 260)
        local state = canvas.Text(fixed, x + 420, y + 2, '', 14.5, kGood, true, 'end')
        if row.human then
            screen.states[row.name] = state
        end
    end

    -- the light that runs along the line while the game works
    local by = H - 78
    local x0, long, piece = 50, W - 100, 180
    canvas.Solid(fixed, x0, by - 1.5, long, 3, 5, Glass.Argb(T.dim, 0.45))
    local light = canvas.Picture(fixed, x0, by - 10, piece, 20, 6, 'ldlight', function()
        return P.Tube(T, 'M' .. (x0 + 10) .. ' ' .. by .. 'H' .. (x0 + piece - 10), 4, 1)
    end)
    local along = LazyVar.Create(0)
    local left, travel = math.floor(x0 * px), math.floor((long - piece) * px)
    light.Left:Set(function() return panel.Left() + left + along() end)
    screen.words = canvas.Text(fixed, W / 2, H - 38, '', 15.5, Glass.Argb(T.soft), false, 'middle')

    --- The line under the light: what the player waits for, else a hint.
    function screen.Say(text)
        if text ~= screen.said then
            screen.said = text
            Fit(screen.words, text, W - 90)
        end
    end

    local still = Anim.ReduceMotion()
    local tips = Prefs.GetOption('loading_tips') and import('/lua/ui/help/loadingtips.lua').Tips
    local at = o.at or 0
    local nextTip, nextLook = 0, 0
    if still then
        along:Set(math.floor(travel / 2))
    end
    screen.Step = function(delta)
        at = at + math.min(delta, 0.1)
        if not still then
            along:Set(math.floor(travel * (0.5 - 0.5 * math.cos(at * 1.5))))
        end
        local now = GetSystemTimeSeconds()
        if not screen.waiting and now >= nextTip then
            nextTip = now + kTipSeconds
            screen.Say(tips and LOC(tips[Random(1, table.getn(tips))]) or '')
        end
        if screen.waiting and now >= nextLook then
            nextLook = now + 0.25
            screen.Look()
        end
    end

    --- Which players are ready, from the game's clients.
    function screen.Look()
        local missing = {}
        for _, client in GetSessionClients() or {} do
            local ready = client.ready or client['local'] or not client.connected
            local state = screen.states[client.name]
            if state then
                state:SetText(ready and LOC('<LOC scfa_load_0005>Ready') or LOC('<LOC scfa_load_0006>Loading'))
                state:SetColor(ready and kGood or Glass.Argb(T.soft))
            end
            if not ready then
                table.insert(missing, client.name)
            end
        end
        screen.Say(table.getn(missing) > 0 and
            LOCF('<LOC scfa_load_0007>Waiting for %s', table.concat(missing, ', ')) or
            LOC('<LOC gamemain_0001>Waiting For Other Players...'))
    end
    return panel
end

--- Shows the screen. `o.info` is what loads; `o.over` in the game's own Lua state: the screen stays until the world
--- plays, then fades. `o.onOpening()` is called once, as soon as the battle shows. Returns it, or nil and why (nothing
--- stays on screen then).
function Open(o)
    if current then
        current.Close()
    end
    local frame = GetFrame(0)
    local screen = { waiting = false }
    local root = Bitmap(frame)
    screen.root = root
    LayoutHelpers.FillParent(root, frame)
    if o.over then
        root.Depth:Set(200) -- FAF's own depth for this screen: the battle's panels are built under it
        if o.info and o.info.replay then
            root.Depth:Set(9700) -- over the replay's bar (replay_timeline.lua) too, which is there already
        end
    end
    root:SetSolidColor('ff020507')
    root.HandleEvent = function() return true end -- the battle under it takes no clicks yet

    function screen.Close()
        if current == screen then
            current = false
        end
        if not IsDestroyed(root) then
            root:Destroy()
        end
    end

    local ok, why = pcall(function()
        local factions = import('/lua/factions.lua').Factions
        local faction = factions[Prefs.GetFromCurrentProfile('LoadingFaction')] or factions[1]
        local picture = Bitmap(root, UIUtil.UIFile(faction.loadingTexture or '/UEF_load.dds'))
        LayoutHelpers.FillParent(picture, root)
        picture.Depth:Set(function() return root.Depth() + 1 end)
        picture:DisableHitTest()
        screen.picture = picture
        local dim = Bitmap(root)
        dim:SetSolidColor('9e020507')
        LayoutHelpers.FillParent(dim, root)
        dim.Depth:Set(function() return root.Depth() + 2 end)
        dim:DisableHitTest()
        screen.dim = dim
        UiScale.Fitted(kWidth * kUnits + 24, 800 * kUnits + 24, function() return Build(o, screen) end)
    end)
    if not ok then
        screen.Close()
        return nil, why
    end
    current = screen

    --- Other players still load: says who, with each one's state.
    function screen.Wait(on)
        screen.waiting = on
        if on then
            screen.Look()
        end
    end

    local opened = false
    local function Opening()
        if not opened then
            opened = true
            if o.onOpening then
                o.onOpening()
            end
        end
    end
    -- Others still load: the window stays, and the battle's own buttons behind it (the menu, to leave) can be used.
    local function Uncover()
        root:SetSolidColor('00000000')
        root.HandleEvent = function() return false end
        root:DisableHitTest()
        screen.picture:Hide()
        screen.dim:Hide()
        Opening()
    end
    local playing, waited = 0, 0
    local leaving = false
    root:SetNeedsFrameUpdate(true)
    root.OnFrame = function(self, delta)
        screen.Step(delta)
        if not o.over or leaving then
            return
        end
        local step = math.min(delta, 0.1)
        if screen.waiting then
            waited = waited + step
            if waited >= kWaitSeconds and not opened then
                Uncover()
            end
        elseif WorldIsPlaying() then
            playing = playing + step
            if playing >= kHoldSeconds then
                leaving = true
                root.HandleEvent = function() return false end
                Anim.DialogOut(root, function()
                    screen.Close()
                    Opening()
                end)
            end
        end
    end
    LOG('LOADING: ' .. (o.over and 'over the battle' or 'open') .. ' (updated visuals)')
    return screen
end
