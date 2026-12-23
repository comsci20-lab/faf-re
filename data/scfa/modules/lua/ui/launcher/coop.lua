-- The launcher's Co-op page (Play > Co-op): FAF's co-op missions (/data/coopMission, grouped by /data/coopScenario's
-- campaigns), the chosen one's picture, story and fastest completions (/data/coopResult), Host this mission (a FAF
-- game on the coop featured mod with the mission's map), and the co-op games open now to join: who is in each and
-- which sim mods it runs, in a table, on the card under the mouse and in the details of the one chosen.

local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local Group = import('/lua/maui/group.lua').Group
local Bitmap = import('/lua/maui/bitmap.lua').Bitmap
local UIUtil = import('/lua/ui/uiutil.lua')
local Theme = import('/scfa/modules/lua/ui/launcher/theme.lua')
local Lang = import('/scfa/modules/lua/ui/launcher/lang.lua')
local T = Lang.T
local N = Lang.N
local Mark = Lang.Mark
local Widgets = import('/scfa/modules/lua/ui/launcher/widgets.lua')
local GameCards = import('/scfa/modules/lua/ui/launcher/gamecards.lua')
local C = Theme.Colors
local Scale = Theme.Scale

local kFactionNames = { uef = 'UEF', aeon = 'Aeon', cybran = 'Cybran', seraphim = 'Seraphim', nomads = 'Nomads' }

-- FAF's API answers (JSON:API): resources by type and id, relationships followed through `included`.
local function Store(doc)
    local store = {}
    local function Add(resource)
        if type(resource) == 'table' and resource.type and resource.id then
            store[resource.type .. ':' .. resource.id] = resource
        end
    end
    for _, resource in (doc and doc.data or {}) do
        Add(resource)
    end
    for _, resource in (doc and doc.included or {}) do
        Add(resource)
    end
    return store
end

local function Rel(store, resource, name)
    local link = resource and resource.relationships and resource.relationships[name]
    local data = link and link.data
    if type(data) ~= 'table' then
        return nil
    end
    if data.type then
        return store[data.type .. ':' .. data.id] or { id = data.id, type = data.type }
    end
    local list = {}
    for _, item in data do
        table.insert(list, store[item.type .. ':' .. item.id] or { id = item.id, type = item.type })
    end
    return list
end

local function Attr(resource, name)
    return resource and resource.attributes and resource.attributes[name]
end

--- Seconds from a number (or FAF's "PT12M34S" / "12:34:56").
local function Seconds(value)
    local seconds = tonumber(value)
    if not seconds and type(value) == 'string' then
        local _, _, h, m, s = string.find(value, '^(%d+):(%d+):(%d+)')
        if h then
            seconds = tonumber(h) * 3600 + tonumber(m) * 60 + tonumber(s)
        else
            local _, _, hh = string.find(value, '(%d+)H')
            local _, _, mm = string.find(value, '(%d+)M')
            local _, _, ss = string.find(value, '([%d%.]+)S')
            seconds = (tonumber(hh) or 0) * 3600 + (tonumber(mm) or 0) * 60 + math.floor(tonumber(ss) or 0)
        end
    end
    return math.floor(seconds or 0)
end

--- "12:34" or "1:02:03" from seconds.
local function Duration(seconds)
    if seconds >= 3600 then
        return string.format('%d:%02d:%02d', math.floor(seconds / 3600), math.mod(math.floor(seconds / 60), 60),
            math.mod(seconds, 60))
    end
    return string.format('%d:%02d', math.floor(seconds / 60), math.mod(seconds, 60))
end

--- Plain text from FAF's descriptions (some carry HTML tags).
local function Plain(text)
    text = string.gsub(tostring(text or ''), '<br%s*/?>', ' ')
    text = string.gsub(text, '<[^>]->', '')
    text = string.gsub(text, '&amp;', '&')
    return (string.gsub(text, '%s+', ' '))
end

--- The mission's planet as a hologram, `px` pixels square, in its faction's light: the globe in lines of light, its
--- lands a faint wash placed by the mission's name, an orbit and the landing zone. A texture path, or nil when this
--- build can't draw SVG. Added in our engine implementation.
local holograms = {}
function PlanetHologram(mission, px)
    if not rawget(_G, 'ScfaUi_Svg') or not mission or px < 16 then
        return nil
    end
    local skin = string.lower(mission.faction or '')
    local id = (mission.folder or mission.name or '') .. '|' .. skin .. '|' .. px
    if holograms[id] ~= nil then
        return holograms[id] or nil
    end
    local palette = import('/scfa/modules/lua/ui/remaster/vector.lua').Palette(skin)
    local glow, core = '#' .. palette.glow, '#' .. palette.core
    local name = mission.name or ''
    local seed = 17
    for i = 1, string.len(name) do
        seed = math.mod(seed * 31 + string.byte(name, i), 9973)
    end
    local function Next()
        seed = math.mod(seed * 1103 + 4271, 9973)
        return seed / 9973
    end
    local function F(value)
        return string.format('%.1f', value)
    end
    local c, r = px / 2, px * 0.3
    local C2 = F(c) .. '" cy="' .. F(c)
    local tilt = 'rotate(-18 ' .. F(c) .. ' ' .. F(c) .. ')'
    local s = {
        '<svg xmlns="http://www.w3.org/2000/svg" width="' .. px .. '" height="' .. px .. '">',
        '<clipPath id="globe"><circle cx="' .. C2 .. '" r="' .. F(r) .. '"/></clipPath>',
        '<circle cx="' .. C2 .. '" r="' .. F(r * 1.08) .. '" fill="' .. glow .. '" opacity="0.2" style="filter: blur(' ..
            F(px * 0.03) .. ')"/>',
        -- the orbit: all of it under the globe, which hides the far side; the near half again over it, below
        '<ellipse cx="' .. C2 .. '" rx="' .. F(r * 1.45) .. '" ry="' .. F(r * 0.32) .. '" transform="' .. tilt ..
            '" fill="none" stroke="' .. glow .. '" stroke-dasharray="2 6" opacity="0.6"/>',
        '<circle cx="' .. C2 .. '" r="' .. F(r) .. '" fill="#020507" opacity="0.85"/>',
        '<g clip-path="url(#globe)"><circle cx="' .. F(c - r * 0.25) .. '" cy="' .. F(c - r * 0.3) .. '" r="' ..
            F(r * 0.75) .. '" fill="' .. glow .. '" opacity="0.14" style="filter: blur(' .. F(r * 0.3) .. ')"/>',
        '<g transform="' .. tilt .. '" fill="none" stroke="' .. glow .. '" stroke-width="1" opacity="0.55">',
    }
    -- the parallels, then the meridians
    for k = -3, 3 do
        local dy = k * r / 4
        local rx = r * math.sqrt(1 - (dy / r) * (dy / r))
        table.insert(s, '<ellipse cx="' .. F(c) .. '" cy="' .. F(c + dy) .. '" rx="' .. F(rx) .. '" ry="' ..
            F(rx * 0.18) .. '"/>')
    end
    for k = 0, 5 do
        table.insert(s, '<ellipse cx="' .. C2 .. '" rx="' .. F(math.max(0.5, r * math.abs(math.cos(k * math.pi / 6)))) ..
            '" ry="' .. F(r) .. '"/>')
    end
    table.insert(s, '</g><g fill="' .. glow .. '" opacity="0.22">')
    -- the lands: four washes the mission's name places
    for _ = 1, 4 do
        local x, y = c + (Next() - 0.5) * 1.3 * r, c + (Next() - 0.5) * 1.3 * r
        table.insert(s, '<ellipse cx="' .. F(x) .. '" cy="' .. F(y) .. '" rx="' .. F((0.25 + Next() * 0.3) * r) ..
            '" ry="' .. F((0.12 + Next() * 0.18) * r) .. '" transform="rotate(' .. F(Next() * 80 - 40) .. ' ' .. F(x) ..
            ' ' .. F(y) .. ')"/>')
    end
    table.insert(s, '</g></g>')
    table.insert(s, '<circle cx="' .. C2 .. '" r="' .. F(r) .. '" fill="none" stroke="' .. core ..
        '" stroke-width="1.4" opacity="0.8"/>')
    table.insert(s, '<path d="M' .. F(c - r * 1.45) .. ' ' .. F(c) .. ' A' .. F(r * 1.45) .. ' ' .. F(r * 0.32) ..
        ' 0 0 0 ' .. F(c + r * 1.45) .. ' ' .. F(c) .. '" transform="' .. tilt .. '" fill="none" stroke="' .. glow ..
        '" stroke-dasharray="2 6" opacity="0.6"/>')
    -- the landing zone, on the lit side
    local lx, ly = c + r * (0.1 + Next() * 0.35), c + r * (Next() * 0.5 - 0.2)
    local mark = math.max(3, px * 0.04)
    table.insert(s, '<circle cx="' .. F(lx) .. '" cy="' .. F(ly) .. '" r="' .. F(mark) .. '" fill="none" stroke="' ..
        core .. '" stroke-width="1.6"/><circle cx="' .. F(lx) .. '" cy="' .. F(ly) .. '" r="' .. F(mark * 0.35) ..
        '" fill="' .. core .. '"/></svg>')
    local texture = ScfaUi_Svg(px, px, { table.concat(s, '') })
    holograms[id] = texture or false
    return texture
end

--- A mission's map from FAF's content server: the mission's own download, else the map vault's by folder name
--- (FAF's vault lists no co-op maps, so that is only for a mission without one). Installed where the game sees it
--- at once; then the mission is hosted. The page's refresh shows how far it got.
function FetchMap(view, mission, after)
    local verb = after and 'start' or 'host'
    local function Say(text, bad)
        view.statusText = text
        view.statusColor = bad and C.bad or C.accent
    end
    if not rawget(_G, 'FafLibrary_InstallMap') or not rawget(_G, 'FafLibrary_Job') then
        Say(after and T("Can't start %s: its map %s isn't on this computer, and this build can't download maps.",
            mission.name, mission.folder) or T("Can't host %s: its map %s isn't on this computer, and this build " ..
            "can't download maps.", mission.name, mission.folder), true)
        return
    end
    local function Wait(id, downloading)
        local state = FafLibrary_Job(id)
        while state and state.state == 'working' do
            if downloading and state.total and state.total > 0 then
                Say(T('Downloading the map of %s... %d %%', mission.name,
                    math.floor((state.received or 0) * 100 / state.total)))
            end
            WaitSeconds(0.25)
            state = FafLibrary_Job(id)
        end
        return state
    end
    view.mapFetch = mission
    Say(T('Downloading the map of %s...', mission.name))
    LOG('LAUNCHER: co-op: ' .. mission.name .. ' needs the map ' .. mission.folder .. '; downloading it')
    ForkThread(function()
        local url, failure = mission.mapUrl, nil
        if (url or '') == '' then
            local id, why = nil, T('this build has no FAF API access')
            if rawget(_G, 'FafLibrary_Api') then
                id, why = FafLibrary_Api('/data/mapVersion',
                    { filter = 'folderName=="' .. mission.folder .. '"', ['page[size]'] = '1' })
            end
            if not id then
                failure = T("FAF's map vault can't be asked: %s", tostring(why))
            else
                local state = Wait(id, false)
                local found = state and state.state == 'done' and state.data and state.data.data
                local version = type(found) == 'table' and found[1]
                url = version and version.attributes and version.attributes.downloadUrl
                if not (state and state.state == 'done') then
                    failure = T("FAF's map vault didn't answer: %s", tostring(state and state.message or T('no answer')))
                elseif not url then
                    failure = T('FAF has no download of the map %s', mission.folder)
                end
            end
        end
        if not failure then
            -- Among the player's maps, not in the app's cache (no forGame): they picked the mission, and it can be
            -- played again without a network.
            local install, err = FafLibrary_InstallMap({ url = url, name = mission.folder })
            local state = install and Wait(install, true)
            if not install or not state or state.state ~= 'done' then
                local why = err or (state and state.message)
                failure = T("the map %s didn't download: %s", mission.folder,
                    (why and why ~= '') and tostring(why) or T("no answer from FAF's content server"))
            end
        end
        Widgets.ForgetScenario(mission.folder)
        if not failure and not Widgets.LocalScenario(mission.folder) then
            failure = T("the map %s downloaded, but the game can't read it", mission.folder)
        end
        view.mapFetch = nil
        if failure then
            WARN('LAUNCHER: co-op: ' .. failure)
            Say(after and T("Can't start %s: %s.", mission.name, failure) or T("Can't host %s: %s.", mission.name, failure),
                true)
            return
        end
        LOG('LAUNCHER: co-op: installed the map ' .. mission.folder)
        -- A game joined or started while the map came: the map stays, the mission isn't hosted over it.
        local status = rawget(_G, 'FafOnline_Status') and FafOnline_Status() or {}
        if status.match == 'preparing' or status.match == 'running' then
            Say(after and T('The map of %s is installed; not started, as a game started meanwhile.', mission.name) or
                T('The map of %s is installed; not hosted, as a game started meanwhile.', mission.name), true)
            return
        end
        if after then
            after(mission)
        else
            view:HostNow(mission)
        end
    end)
end

--- Stands Play alone and Host side by side at the bottom of `detail`, whose bottom edge Host is on already: each as wide
--- as its label asks, the rest shared evenly. Labels too long for that on a small screen, as the Russian ones, put Play
--- alone over Host, both the whole width.
function PlaceActions(detail, alone, host)
    local function Content(button) return button.icon.Width() + Scale(8) + button.text.Width() end
    local function Spare() return detail.Width() - Scale(48) - Content(alone) - Content(host) end
    local function SideBySide() return Spare() >= Scale(32) end -- 8 units beside each label
    local function Left() return detail.Left() + Scale(20) end
    local function Right() return detail.Right() - Scale(20) end
    alone.Left:Set(Left)
    alone.Right:Set(function()
        return SideBySide() and Left() + Content(alone) + math.floor(Spare() / 2) or Right()
    end)
    alone.Top:Set(function() return SideBySide() and host.Top() or host.Top() - Scale(8) - alone.Height() end)
    host.Left:Set(function() return SideBySide() and alone.Right() + Scale(8) or Left() end)
    host.Right:Set(Right)
end

function Build(launcher, page)
    local view = { missions = nil, results = {}, jobs = {}, thumbJobs = {}, tab = 'mission' }
    launcher.coopView = view
    local low = Theme.Low()

    local body = Group(page)
    body.Left:Set(page.Left)
    body.Right:Set(page.Right)
    body.Top:Set(page.Top) -- no page title of its own: the strip of tabs above says Co-op
    body.Bottom:Set(page.Bottom)
    Theme.SizeFromEdges(body)

    -- On the right the chosen mission, or the chosen game; on the left the missions over the games open now. A low
    -- window has room for one of the lists: the tabs, over them there, turn both sides.
    local side = Group(body)
    side.Right:Set(body.Right)
    side.Top:Set(body.Top)
    side.Bottom:Set(body.Bottom)
    side.Width:Set(low and Scale(340) or function()
        local room = LayoutHelpers.InvScaleNumber(body.Width())
        return Scale(room >= 1300 and 380 or (room >= 900 and 320 or 270))
    end)
    side.Left:Set(function() return side.Right() - side.Width() end)
    side.Height:Set(function() return side.Bottom() - side.Top() end)
    local listArea = Group(body)
    listArea.Left:Set(body.Left)
    listArea.Top:Set(body.Top)
    listArea.Bottom:Set(body.Bottom)
    listArea.Right:Set(function() return side.Left() - Scale(low and 12 or 24) end)
    Theme.SizeFromEdges(listArea)
    view.tabs = Widgets.Tabs(low and listArea or side, low and { { 'mission', T('Missions') }, { 'game', T('Open games') } } or
        { { 'mission', T('Mission') }, { 'game', T('Game') } }, function(key)
        view.tab = key
        view:Paint()
    end)

    -- The missions.
    local missionColumns = {
        { Mark('Mission'), low and 0.56 or 0.46, function(item) return item.name end },
        { Mark('Campaign'), low and 0.44 or 0.36, function(item) return item.campaign end, C.muted },
        { Mark('Faction'), 0.18, function(item) return item.faction end, C.subtle },
    }
    if low then
        table.remove(missionColumns, 3) -- the details say it
    end
    view.list = Widgets.VirtualList(listArea, missionColumns, function(item, double)
        view.tab = 'mission'
        view:Choose(item)
        if double then
            view:Host()
        end
    end, { sort = 'coop_missions' })
    view.list.Left:Set(listArea.Left)
    view.list.Right:Set(listArea.Right)
    if low then
        view.list.Top:Set(function() return view.tabs.Bottom() + Scale(4) end)
        view.list.Bottom:Set(function() return listArea.Bottom() - Scale(20) end)
    else
        view.list.Top:Set(listArea.Top)
        view.list.Bottom:Set(function() return listArea.Top() + math.floor(listArea.Height() * 0.46) end)
    end
    Theme.SizeFromEdges(view.list)
    view.listNote = Theme.Paragraph(listArea, 13, C.subtle)
    view.listNote.Left:Set(listArea.Left)
    view.listNote.Right:Set(listArea.Right)
    view.listNote.Top:Set(function() return view.list.Top() + Scale(40) end)
    view.loader = Theme.Loader(listArea)
    LayoutHelpers.AtHorizontalCenterIn(view.loader, listArea)
    view.loader.Top:Set(function() return view.list.Top() + math.floor(view.list.Height() / 2) end)

    -- The games open now.
    local gamesCaption = Theme.Caption(listArea, T('Co-op games open now'), C.accent)
    gamesCaption.Left:Set(listArea.Left)
    gamesCaption.Top:Set(function() return view.list.Bottom() + Scale(18) end)
    view.gamesCount = Theme.Text(listArea, '', 11, C.subtle)
    view.gamesCount.Left:Set(function() return gamesCaption.Right() + Scale(10) end)
    LayoutHelpers.AtVerticalCenterIn(view.gamesCount, gamesCaption)
    local gameColumns = {
        { Mark('Mission'), low and 0.34 or 0.20, function(item) return GameCards.MapName(item.map) end, least = 100 },
        { Mark('Title'), low and 0.28 or 0.18, function(item) return item.title end, C.muted, least = 110 },
        { Mark('Players'), low and 0.15 or 0.08, function(item) return string.format('%d / %d', item.seats, item.maxPlayers) end,
            C.text, sort = function(item) return item.seats end },
        { Mark('Avg. rating'), 0.10, function(item) return item.average and tostring(item.average) or '-' end, C.gold,
            sort = function(item) return item.average end },
        { Mark('Host'), 0.11, function(item) return item.host end, C.muted, least = 70 },
        { Mark('Lifetime'), 0.07, function(item) return GameCards.OpenFor(item) end, C.subtle,
            sort = function(item) return item.openSeconds end },
        { Mark('Access'), low and 0.23 or 0.08, function(item)
            if item.password then
                return { T('Password'), C.bad }
            elseif item.visibility == 'friends' then
                return { T('Friends'), C.good }
            end
            return nil
        end, kind = 'badge' },
        { Mark('Mods'), 0.18, function(item)
            local count = table.getn(item.mods or {})
            return count > 1 and (count .. ': ' .. item.modsText) or item.modsText
        end, C.warn, sort = function(item) return item.modsText end, least = 80 },
    }
    if low then -- the rest is in the details
        table.remove(gameColumns, 8)
        for _ = 1, 3 do
            table.remove(gameColumns, 4)
        end
    end
    view.games = Widgets.VirtualList(listArea, gameColumns, function(item, double)
        view.gameKey = item.key
        view.tab = 'game'
        launcher.lastError = false
        local mission = GameCards.MissionOf(item.map)
        if mission then
            view:Choose(mission)
        else
            view:Paint()
        end
        if double then
            launcher:JoinGame(item)
        end
    end, {
        sort = 'coop_games',
        onHover = not low and function(item, row) -- the details beside the list show it
            view.hover:Want(item, row)
        end or nil,
    })
    view.games.Left:Set(listArea.Left)
    view.games.Right:Set(listArea.Right)
    view.games.Top:Set(low and view.list.Top or function() return gamesCaption.Bottom() + Scale(8) end)
    view.games.Bottom:Set(low and view.list.Bottom or function() return listArea.Bottom() - Scale(26) end)
    Theme.SizeFromEdges(view.games)
    view.gamesNote = Theme.Text(listArea, '', 13, C.subtle)
    view.gamesNote.Left:Set(function() return listArea.Left() + Scale(10) end)
    view.gamesNote.Top:Set(function() return view.games.Top() + Scale(36) end)
    view.status = Theme.Cell(listArea, 12, C.muted)
    view.status.Left:Set(listArea.Left)
    view.status.Right:Set(listArea.Right)
    view.status.Bottom:Set(function() return listArea.Bottom() - Scale(2) end)
    view.hover = GameCards.HoverCard(body, launcher)

    -- The chosen mission and the chosen game, a tab each.
    if low then
        view.tabs.Left:Set(listArea.Left)
        view.tabs.Right:Set(listArea.Right)
        view.tabs.Top:Set(listArea.Top)
    else
        view.tabs.Left:Set(side.Left)
        view.tabs.Right:Set(side.Right)
        view.tabs.Top:Set(function() return side.Top() - Scale(12) end)
    end
    view.gamePanel = GameCards.DetailsPanel(side, launcher, {
        hint = T('Pick an open game to see its players.'),
        joinHint = Theme.Clicks('Or double-click it in the list.'),
        onJoin = function()
            if view.game then
                launcher:JoinGame(view.game)
            end
        end,
    })
    local detail = Theme.Panel(side, C.panel, C.line)
    Theme.Brackets(detail, C.accent)
    view.missionPanel = detail
    for _, loopPanel in { view.gamePanel, detail } do
        local panel = loopPanel
        panel.Left:Set(side.Left)
        panel.Right:Set(side.Right)
        panel.Top:Set(low and side.Top or function() return view.tabs.Bottom() + Scale(4) end)
        panel.Bottom:Set(side.Bottom)
        Theme.SizeFromEdges(panel)
    end
    Theme.SetVisible(view.gamePanel, false)

    local function Inside(control, gap)
        control.Left:Set(function() return detail.Left() + Scale(gap or 20) end)
        control.Right:Set(function() return detail.Right() - Scale(gap or 20) end)
    end
    -- The picture is square (FAF's mission thumbnails are): smaller on a short screen. In a low window the name, the
    -- facts and Host stand beside it, the story and the completions under it.
    view.picture = Theme.Panel(detail, C.field, C.line)
    view.picture.Width:Set(low and Scale(82) or function() return math.min(Scale(170), math.floor(detail.Height() * 0.22)) end)
    view.picture.Height:Set(view.picture.Width)
    view.picture.Left:Set(function()
        return detail.Left() + (low and Scale(14) or math.floor((detail.Width() - view.picture.Width()) / 2))
    end)
    LayoutHelpers.AtTopIn(view.picture, detail, low and 14 or 20)
    view.pictureMap = Bitmap(view.picture)
    view.pictureMap:DisableHitTest()
    LayoutHelpers.FillParentFixedBorder(view.pictureMap, view.picture, 1)
    view.pictureMap.Depth:Set(function() return view.picture.Depth() + 2 end)
    view.placeholder = Theme.Icon(view.picture, 'maps', 40, C.subtle, 1.5)
    -- Added in our engine implementation: where FAF has no picture, the mission's planet as a hologram.
    view.hologram = Bitmap(view.picture)
    view.hologram:DisableHitTest()
    LayoutHelpers.FillParentFixedBorder(view.hologram, view.picture, 1)
    view.hologram.Depth:Set(function() return view.picture.Depth() + 2 end)
    LayoutHelpers.AtCenterIn(view.placeholder, view.picture)
    view.name = Theme.Cell(detail, low and 15 or 18, C.text, true)
    view.facts = Theme.Cell(detail, 12, C.muted)
    view.facts.Top:Set(function() return view.name.Bottom() + Scale(low and 2 or 4) end)
    view.story = Theme.Paragraph(detail, 13, C.muted)
    Inside(view.story, low and 14 or 20)
    view.hostButton = Theme.Button(detail, T('Host this mission'), function() view:Host() end, 'primary',
        { icon = 'plus', height = low and 36 or 40 })
    view.hostButton.Width:Set(function() return view.hostButton.Right() - view.hostButton.Left() end)
    -- Added in our engine implementation: the mission alone and offline (Launcher:PlayCoopAlone), beside Host.
    view.aloneButton = Theme.Button(detail, T('Play alone'), function() view:PlayAlone() end, 'secondary',
        { icon = 'play', height = low and 36 or 40 })
    view.aloneButton.Width:Set(function() return view.aloneButton.Right() - view.aloneButton.Left() end)
    if low then
        for _, control in { view.name, view.facts, view.hostButton } do
            control.Left:Set(function() return view.picture.Right() + Scale(12) end)
            control.Right:Set(function() return detail.Right() - Scale(14) end)
        end
        view.name.Top:Set(view.picture.Top)
        view.hostButton.Bottom:Set(view.picture.Bottom)
        view.aloneButton.Left:Set(view.hostButton.Left)
        view.aloneButton.Right:Set(view.hostButton.Right)
        view.aloneButton.Top:Set(view.hostButton.Top)
        Theme.SetVisible(view.aloneButton, false) -- a low window keeps Host alone
        view.story.Top:Set(function() return view.picture.Bottom() + Scale(8) end)
    else
        Inside(view.name)
        view.name.Top:Set(function() return view.picture.Bottom() + Scale(14) end)
        Inside(view.facts)
        view.story.Top:Set(function() return view.facts.Bottom() + Scale(10) end)
        LayoutHelpers.AtBottomIn(view.hostButton, detail, 18)
        PlaceActions(detail, view.aloneButton, view.hostButton)
    end
    -- How the mission is played, over Host: the faction FAF's lobby starts you as (its LastFaction pref, which the
    -- lobby reads), each in its own faction's light; the difficulty (the co-op lobby's Difficulty option, keys 1 to
    -- 3, which the lobby starts from the LobbyOpt_Difficulty pref); and how many players the fastest completions are
    -- shown for.
    local Prefs = import('/lua/user/prefs.lua')
    local Palette = import('/scfa/modules/lua/ui/remaster/vector.lua').Palette
    local kPlayFactions = {
        { key = 'uef', name = 'UEF', index = 1 }, { key = 'aeon', name = 'Aeon', index = 2 },
        { key = 'cybran', name = 'Cybran', index = 3 },
    }
    local kDifficulties = { { label = T('Easy'), key = 1 }, { label = T('Medium'), key = 2 },
        { label = T('Hard'), key = 3 } }
    local kPlayerCounts = { { label = T('Any'), count = 0 }, { label = '1', count = 1 }, { label = '2', count = 2 },
        { label = '3', count = 3 }, { label = '4', count = 4 } }
    view.playersShown = 0
    view.play = Group(detail)
    Inside(view.play)
    view.play.Width:Set(function() return view.play.Right() - view.play.Left() end)
    view.play.Height:Set(Scale(182))
    view.play.Bottom:Set(function() return view.aloneButton.Top() - Scale(14) end)
    view.play.Top:Set(function() return view.play.Bottom() - view.play.Height() end)
    local factionCaption = Theme.Caption(view.play, T('Your faction'), C.accent)
    factionCaption.Left:Set(view.play.Left)
    factionCaption.Top:Set(view.play.Top)
    local difficultyCaption = Theme.Caption(view.play, T('Difficulty'), C.accent)
    difficultyCaption.Left:Set(view.play.Left)
    difficultyCaption.Top:Set(function() return view.play.Top() + Scale(64) end)
    local playersCaption = Theme.Caption(view.play, T('Players'), C.accent)
    playersCaption.Left:Set(view.play.Left)
    playersCaption.Top:Set(function() return view.play.Top() + Scale(122) end)
    --- A choice button of `count` in a row under `top()`: a panel, its label centred, clicks to `onClick`.
    local function Choice(index, count, top, height, label, onClick)
        local button = Theme.Panel(view.play, C.field, C.line)
        button.Left:Set(function()
            return view.play.Left() + math.floor((index - 1) * (view.play.Width() + Scale(8)) / count)
        end)
        button.Width:Set(function() return math.floor((view.play.Width() + Scale(8)) / count) - Scale(8) end)
        button.Top:Set(top)
        button.Height:Set(Scale(height))
        button.text = Theme.Text(button, label, 13, C.text, true)
        LayoutHelpers.AtCenterIn(button.text, button)
        Theme.HitArea(button, function(self, event)
            if event.Type == 'ButtonPress' then
                onClick()
                return true
            elseif event.Type == 'MouseEnter' or event.Type == 'MouseExit' then
                button.over = event.Type == 'MouseEnter'
                view:PaintPlay()
            end
            return false
        end)
        return button
    end
    view.factionButtons = {}
    for i, faction in kPlayFactions do
        local chosen = faction
        local button = Choice(i, table.getn(kPlayFactions), function() return factionCaption.Bottom() + Scale(6) end, 36,
            faction.name, function()
                Prefs.SetToCurrentProfile('LastFaction', chosen.index)
                view:PaintPlay()
            end)
        button.faction = faction
        local icon = UIUtil.UIFile('/faction_icon-sm/' .. faction.key .. '_ico.dds')
        if icon and DiskGetFileInfo(icon) then
            button.icon = Bitmap(button, icon)
            button.icon:DisableHitTest()
            LayoutHelpers.SetDimensions(button.icon, 20, 20)
            Theme.CenterPair(button, button.icon, button.text, 6)
        end
        table.insert(view.factionButtons, button)
    end
    view.difficultyButtons = {}
    for i, choice in kDifficulties do
        local key = choice.key
        local button = Choice(i, table.getn(kDifficulties), function() return difficultyCaption.Bottom() + Scale(6) end,
            28, choice.label, function()
                Prefs.SetToCurrentProfile('LobbyOpt_Difficulty', key)
                view:PaintPlay()
            end)
        button.key = key
        table.insert(view.difficultyButtons, button)
    end
    view.countButtons = {}
    for i, choice in kPlayerCounts do
        local count = choice.count
        local button = Choice(i, table.getn(kPlayerCounts), function() return playersCaption.Bottom() + Scale(6) end,
            28, choice.label, function()
                view.playersShown = count
                view:Paint()
            end)
        button.count = count
        table.insert(view.countButtons, button)
    end
    --- The faction and count buttons' colours: the chosen one lit in its light, the others dim.
    function view:PaintPlay()
        local current = Prefs.GetFromCurrentProfile('LastFaction') or 1
        for _, button in self.factionButtons do
            local palette = Palette(button.faction.key)
            local lit = current == button.faction.index
            local glow, core, dim = 'ff' .. palette.glow, 'ff' .. palette.core, 'ff' .. palette.dim
            button:SetColors(Theme.WithAlpha(glow, lit and 0.26 or (button.over and 0.12 or 0.04)),
                lit and core or (button.over and glow or dim))
            Theme.SetColor(button.text, lit and 'ffffffff' or ('ff' .. palette.soft))
        end
        -- The co-op lobby's own default is Hard (3).
        local difficulty = Prefs.GetFromCurrentProfile('LobbyOpt_Difficulty') or 3
        for _, button in self.difficultyButtons do
            local lit = difficulty == button.key
            button:SetColors(lit and Theme.WithAlpha(C.accent, 0.22) or (button.over and C.raised or C.field),
                lit and C.accent or (button.over and C.lineStrong or C.line))
            Theme.SetColor(button.text, lit and C.text or C.muted)
        end
        for _, button in self.countButtons do
            local lit = self.playersShown == button.count
            button:SetColors(lit and Theme.WithAlpha(C.accent, 0.22) or (button.over and C.raised or C.field),
                lit and C.accent or (button.over and C.lineStrong or C.line))
            Theme.SetColor(button.text, lit and C.text or C.muted)
        end
    end
    view:PaintPlay()
    Theme.SetVisible(view.play, not low)

    --- Where the story and the completions end: over the play choices, in a low window at the panel's foot.
    local function Foot()
        return low and detail.Bottom() - Scale(2) or view.play.Top() - Scale(4)
    end

    -- The fastest completions under the story, in what room it leaves.
    view.timesCaption = Theme.Caption(detail, T('Fastest completions'), C.accent)
    view.timesCaption.Left:Set(view.story.Left)
    view.timesCaption.Top:Set(function() return view.story.Bottom() + Scale(low and 8 or 16) end)
    view.times = Widgets.VirtualList(detail, {
        { Mark('Time'), 0.22, function(item) return item.time end, C.gold, sort = function(item) return item.seconds end },
        { Mark('Players'), 0.50, function(item) return item.players end },
        { Mark('Secondary'), 0.28, function(item) return item.secondary end, C.muted },
    }, function(item) end, low and { rowHeight = 24 } or nil)
    Inside(view.times, low and 14 or 20)
    view.times.Top:Set(function() return view.timesCaption.Bottom() + Scale(low and 0 or 6) end)
    view.times.Bottom:Set(function() return Foot() - Scale(12) end)
    Theme.SizeFromEdges(view.times)

    ----------------------------------------------------------------------------------------------------------------

    local function Ask(key, path, query, done)
        if not rawget(_G, 'FafLibrary_Api') then
            view.failure = T('This build has no FAF API access.')
            return
        end
        local id, why = FafLibrary_Api(path, query)
        if not id then
            view.failure = tostring(why)
            return
        end
        view.jobs[key] = { id = id, done = done }
    end

    function view:Load()
        self.loading = true
        Ask('missions', '/data/coopScenario', { include = 'maps', sort = 'order', ['page[size]'] = '1000' }, function(doc)
            local store = Store(doc)
            local missions = {}
            for _, scenario in (doc.data or {}) do
                local faction = kFactionNames[string.lower(tostring(Attr(scenario, 'faction') or ''))] or ''
                for _, mission in (Rel(store, scenario, 'maps') or {}) do
                    if mission.attributes then
                        table.insert(missions, {
                            key = mission.id, id = mission.id, name = Attr(mission, 'name') or '?',
                            campaign = Attr(scenario, 'name') or '', faction = faction,
                            scenarioOrder = Attr(scenario, 'order') or 0, order = Attr(mission, 'order') or 0,
                            story = Plain(Attr(mission, 'description')),
                            folder = Attr(mission, 'mapFolderName') or Attr(mission, 'folderName') or '',
                            mapUrl = Attr(mission, 'downloadUrl'),
                            thumbnail = Attr(mission, 'thumbnailUrlLarge') or Attr(mission, 'thumbnailUrlSmall'),
                            version = Attr(mission, 'version'),
                        })
                    end
                end
            end
            table.sort(missions, function(a, b)
                if a.scenarioOrder ~= b.scenarioOrder then
                    return a.scenarioOrder < b.scenarioOrder
                end
                return a.order < b.order
            end)
            view.missions = missions
            GameCards.SetMissions(missions)
        end)
    end

    function view:Choose(mission)
        self.chosen = mission
        self.list.selectedKey = mission.key
        if not self.results[mission.id] and not self.jobs['results' .. mission.id] then
            local id = mission.id
            Ask('results' .. id, '/data/coopResult', { filter = 'mission==' .. id, sort = 'duration',
                ['page[size]'] = '20', include = 'game.playerStats.player' }, function(doc)
                local store = Store(doc)
                local rows = {}
                for index, result in (doc.data or {}) do
                    local names = {}
                    local game = Rel(store, result, 'game')
                    for _, stats in (game and Rel(store, game, 'playerStats') or {}) do
                        local player = Rel(store, stats, 'player')
                        if player and Attr(player, 'login') then
                            table.insert(names, Attr(player, 'login'))
                        end
                    end
                    local seconds = Seconds(Attr(result, 'duration'))
                    table.insert(rows, { key = result.id, time = Duration(seconds), seconds = seconds,
                        count = tonumber(Attr(result, 'playerCount') or '') or table.getn(names),
                        players = table.getn(names) > 0 and table.concat(names, ', ') or
                            T('%s players', tostring(Attr(result, 'playerCount') or '?')),
                        secondary = Attr(result, 'secondaryObjectives') and T('all') or '' })
                end
                view.results[id] = rows
            end)
        end
        self:Paint()
    end

    --- Hosts the chosen mission. A map that isn't on this computer is downloaded first, and the mission is hosted once
    --- it is in.
    function view:Host()
        local mission = self.chosen
        if not mission or mission.folder == '' then
            return
        end
        -- An older error would stand in the status line over this host's own progress or error.
        launcher.lastError = false
        if self.mapFetch then
            self.statusText = T('Still getting the map of %s; it is hosted once the map is here.', self.mapFetch.name)
            self.statusColor = C.accent
        elseif Widgets.LocalScenario(mission.folder) then
            self:HostNow(mission)
        else
            FetchMap(self, mission)
        end
        self:Paint()
    end

    --- The chosen mission alone and offline; a map that isn't on this computer is downloaded first.
    function view:PlayAlone()
        local mission = self.chosen
        if not mission or mission.folder == '' then
            return
        end
        launcher.lastError = false
        local function Start(chosen)
            local ok, why = launcher:PlayCoopAlone(chosen.folder)
            self.statusText = ok and T('Starting %s...', chosen.name) or tostring(why)
            self.statusColor = ok and C.accent or C.bad
        end
        if self.mapFetch then
            self.statusText = T('Still getting the map of %s.', self.mapFetch.name)
            self.statusColor = C.accent
        elseif Widgets.LocalScenario(mission.folder) then
            Start(mission)
        else
            FetchMap(self, mission, Start)
        end
        self:Paint()
    end

    function view:HostNow(mission)
        local ok, why = launcher:HostRequest({ title = mission.name, map = mission.folder, mod = 'coop',
            visibility = 'public' })
        self.statusText = ok and T('Hosting %s...', mission.name) or tostring(why)
        self.statusColor = ok and C.accent or C.bad
        LOG('LAUNCHER: co-op: host ' .. mission.name .. ' (' .. mission.folder .. '): ' .. tostring(ok) ..
            (ok and '' or (', ' .. tostring(why))))
    end


    function view:Poll()
        for key, job in self.jobs do
            local state = FafLibrary_Job(job.id)
            if not state or state.state ~= 'working' then
                self.jobs[key] = nil
                if state and state.state == 'done' then
                    local ok, err = pcall(job.done, state.data or {})
                    if not ok then
                        WARN('LAUNCHER: co-op: reading ' .. key .. ' failed: ' .. tostring(err))
                    end
                else
                    self.failure = (state and state.message ~= '' and state.message) or T("FAF's API didn't answer.")
                end
                self.loading = false
                break -- a finished job may start another; the next refresh takes the rest
            end
        end
    end

    function view:Paint()
        local mission = self.chosen
        Theme.SetVisible(self.loader, self.missions == nil and not self.failure)
        local note = ''
        if self.failure and not self.missions then
            note = T("The missions didn't load: %s", self.failure)
        elseif self.missions and table.getn(self.missions) == 0 then
            note = T('FAF lists no co-op missions.')
        end
        self.listNote:SetText(note, self.failure and C.bad or C.subtle)
        if self.missions and self.list.items ~= self.missions then
            self.list:SetItems(self.missions)
        end
        self.list:Paint()
        if low then
            Theme.SetVisible(self.list, self.tab == 'mission')
            Theme.SetVisible(self.listNote, self.tab == 'mission')
            Theme.SetVisible(self.loader, self.tab == 'mission' and self.missions == nil and not self.failure)
            Theme.SetVisible(self.games, self.tab == 'game')
            Theme.SetVisible(self.gamesNote, self.tab == 'game')
            Theme.SetVisible(gamesCaption, false)
            Theme.SetVisible(self.gamesCount, false)
        end
        Theme.SetVisible(self.missionPanel, self.tab == 'mission')
        Theme.SetVisible(self.gamePanel, self.tab == 'game')
        Theme.SetText(self.name, mission and mission.name or '')
        Theme.SetText(self.facts, mission and ((mission.campaign ~= '' and mission.campaign or T('Co-op')) ..
            (mission.faction ~= '' and ('  -  ' .. mission.faction) or '') .. (mission.version and ('  -  v' ..
            mission.version) or '')) or '')
        -- The story takes the lines that leave the completions a few rows; on a short screen the completions go, then
        -- the story.
        local room = Foot() - self.story.Top()
        local showTimes = room >= Scale(130 + 2 * 17)
        local lines = math.max(0, math.floor((room - Scale(showTimes and 130 or 12)) / Scale(17)))
        Theme.SetVisible(self.timesCaption, showTimes)
        Theme.SetVisible(self.times, showTimes)
        if self.storyFor ~= mission or self.storyLines ~= lines then
            self.storyFor = mission
            self.storyLines = lines
            self.story.maxLines = lines
            self.story:SetText(mission and lines > 0 and mission.story or '', C.muted)
        end
        -- The mission's picture from FAF's content server: downloaded once, readable after the download is mounted.
        local picture = nil
        if mission and mission.thumbnail and rawget(_G, 'FafLibrary_Thumbnail') then
            local path, job = FafLibrary_Thumbnail(mission.thumbnail)
            picture = path
            if not path and job and job > 0 and not self.thumbJobs[job] then
                self.thumbJobs[job] = true
            elseif not path and job == 0 then
                self.mountWanted = true
            end
        end
        for job in self.thumbJobs do
            local state = FafLibrary_Job(job)
            if not state or state.state ~= 'working' then
                self.thumbJobs[job] = nil
                self.mountWanted = true
            end
        end
        if self.mountWanted and not next(self.thumbJobs) then
            self.mountWanted = false
            FafLibrary_MountThumbnails()
        end
        if picture and self.shownPicture ~= picture then
            self.shownPicture = picture
            self.pictureMap:SetTexture(picture)
        end
        local hologram = nil
        if not picture and mission then
            hologram = PlanetHologram(mission, math.floor(self.picture.Width()) - 2)
            if hologram and self.shownHologram ~= hologram then
                self.shownHologram = hologram
                self.hologram:SetTexture(hologram)
            end
        end
        Theme.SetVisible(self.pictureMap, picture ~= nil)
        Theme.SetVisible(self.hologram, hologram ~= nil)
        Theme.SetVisible(self.placeholder, picture == nil and hologram == nil)
        local results = mission and self.results[mission.id]
        -- Only the completions by the chosen number of players (kept until the results or the count change).
        if results and self.playersShown > 0 then
            if self.filteredFrom ~= results or self.filteredFor ~= self.playersShown then
                self.filteredFrom, self.filteredFor = results, self.playersShown
                self.filtered = {}
                for _, row in results do
                    if row.count == self.playersShown then
                        table.insert(self.filtered, row)
                    end
                end
            end
            results = self.filtered
        end
        self:PaintPlay()
        self.times:SetItems(results or {})
        -- The co-op games FAF's lobby lists as open now: the ones to join first, then the newest.
        local status = launcher.lastStatus or {}
        local games, players = {}, 0
        self.game = nil
        for _, game in (rawget(_G, 'FafOnline_Games') and GameCards.OpenGames(launcher) or {}) do
            if game.featuredMod == 'coop' and game.state == 'open' then
                game.source = 'faf'
                game.key = 'faf:' .. game.uid
                game.color = GameCards.WhyNotJoinable(game, status) and C.muted or nil
                local _, average = GameCards.TeamFigures(game)
                game.average = average
                game.modsText = GameCards.SimModsText(game)
                game.seats = GameCards.Seats(game)
                players = players + game.seats
                if game.key == self.gameKey then
                    self.game = game
                end
                table.insert(games, game)
            end
        end
        table.sort(games, function(a, b)
            if (a.color == nil) ~= (b.color == nil) then
                return a.color == nil
            elseif a.openSeconds ~= b.openSeconds then
                return a.openSeconds ~= nil and (b.openSeconds == nil or a.openSeconds < b.openSeconds)
            end
            return a.uid < b.uid
        end)
        self.games.selectedKey = self.game and self.gameKey or false
        self.games:SetItems(games)
        self.hover:Follow(games)
        local count = table.getn(games)
        self.tabs:Set(self.tab, low and { mission = self.missions and table.getn(self.missions), game = count } or {})
        Theme.SetText(self.gamesCount, count == 0 and '' or (N(count, '%d game', '%d games') .. ', ' ..
            N(players, '%d player', '%d players') .. '  -  ' .. Theme.Clicks('double-click to join')))
        Theme.SetText(self.gamesNote, count > 0 and '' or (status.lobby == 'signedin' and
            T('No open co-op game right now. Host a mission.') or T('Connect to FAF on Custom games to see the open games.')))
        if self.tab == 'game' then
            self.gamePanel:ShowGame(self.game, status, self.gameKey and T('That game has started or closed.') or nil)
        end
        self.hostButton:SetEnabled(not launcher.hosted and mission ~= nil and status.lobby == 'signedin')
        self.aloneButton:SetEnabled(not launcher.hosted)
        -- What is going on: a game starting, why a join or a host didn't go.
        local line, color = self.statusText or '', self.statusColor or C.muted
        if launcher.hosted then
            line, color = T('You stay connected to the lobby. Switching games requires confirmation.'), C.accent
        elseif status.match == 'preparing' or status.match == 'running' then
            line, color = status.matchMessage ~= '' and status.matchMessage or T('Starting the game'), C.accent
        elseif status.match == 'failed' and (status.matchMessage or '') ~= '' then
            line, color = status.matchMessage, C.bad
        elseif launcher.lastError then
            line, color = launcher.lastError, C.bad
        elseif status.lobby ~= 'signedin' and count > 0 then
            line, color = T('The connection to FAF broke off: this list is from before.'), C.bad
        end
        Theme.SetText(self.status, line)
        Theme.SetColor(self.status, color)
        Theme.SetText(self.timesCaption, Theme.Upper(self.playersShown > 0 and
            N(self.playersShown, 'Fastest completions, %d player', 'Fastest completions, %d players') or
            T('Fastest completions')) .. (results and ('  -  ' .. table.getn(results)) or ''))
    end

    --- Reads the missions, once, whichever page asks first.
    function view:WantMissions()
        if not self.missions and not self.loading and not self.failure then
            self:Load()
        end
        if not self.missions then
            self:Poll()
        end
    end

    function view:Refresh()
        self:WantMissions()
        self:Poll()
        -- Custom Games needs only the names. Fetch scores and paint the first mission on the Co-op page.
        if not self.chosen and self.missions and self.missions[1] then
            self:Choose(self.missions[1])
        else
            self:Paint()
        end
    end

    return view
end
