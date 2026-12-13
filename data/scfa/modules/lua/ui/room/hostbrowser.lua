-- A launcher-style overlay. FAF's room stays alive underneath until the host confirms leaving.
local Theme = import('/scfa/modules/lua/ui/launcher/theme.lua')
local Widgets = import('/scfa/modules/lua/ui/launcher/widgets.lua')
local Cards = import('/scfa/modules/lua/ui/launcher/gamecards.lua')
local L = import('/lua/maui/layouthelpers.lua')
local C = Theme.Colors
local Scale = Theme.Scale

local function Line(panel, top, size, color, right)
    local label = Theme.Cell(panel, size, color, true)
    L.AtLeftTopIn(label, panel, 24, top)
    L.AtRightIn(label, panel, right or 24)
    return label
end

local function FindGame(uid)
    local status = FafOnline_Status()
    if status.lobby ~= 'signedin' or status.match ~= 'running' then
        return 'Disconnected from FAF. Your room may no longer be listed.'
    end
    for _, game in ipairs(FafOnline_Games()) do
        if game.uid == uid and uid ~= status.matchGame then
            return Cards.WhyNotJoinable(game, status)
        end
    end
    return 'That game is no longer listed.'
end

function Open(view)
    local api = view.api
    if not api.IsHost() or view.browser then return end
    local w, h = Widgets.FrameUnits()
    local width = math.min(1040, w - 40)
    local cover = Widgets.Modal(view.root, width, math.min(650, h - 40))
    view.browser = cover
    local panel = cover.panel
    local heading = Line(panel, 23, 17, C.accent, 316)
    local notice = Line(panel, 56, 13, C.text)
    local summary = Line(panel, 86, 13, C.muted)
    local detail = Theme.Cell(panel, 13, C.muted)
    L.AtLeftIn(detail, panel, 24)
    L.AtRightIn(detail, panel, 210)
    L.AtBottomIn(detail, panel, 32)
    local function Back()
        view.browser = nil
        cover:Destroy()
    end
    local function Confirm(game)
        local dialog = Widgets.Modal(cover, math.min(540, width), 186)
        local box = dialog.panel
        Theme.SetText(Line(box, 20, 17, C.text), game and 'Close your lobby and switch games?' or 'Close your lobby?')
        Theme.SetText(Line(box, 54, 13, C.warn), 'Everyone in your room will be disconnected.')
        Theme.SetText(Line(box, 78, 13, C.text), game and ('Join ' .. game.title .. ' hosted by ' .. game.host) or
            'You will return to the game browser.')
        local cancel = Theme.Button(box, 'Cancel', function() dialog:Destroy() end, 'ghost', { width = 110 })
        L.AtLeftIn(cancel, box, 24)
        L.AtBottomIn(cancel, box, 20)
        local yes = Theme.Button(box, game and 'Close and join' or 'Close lobby', function()
            if not api.IsHost() then return end
            if game then
                local why = FindGame(game.uid)
                if why then
                    dialog:Destroy()
                    Widgets.Message(cover, 'Still hosting', why)
                    return
                end
                -- The launcher is rebuilt after ReturnToMenu. Pass only the confirmed ID across that transition.
                SetFrontEndData('scfaHostedRoomJoin', game.uid)
            end
            Back()
            -- Match FAF's confirmed exit path, including removal of its lobby Escape handler.
            import('/lua/ui/dialogs/eschandler.lua').PopEscapeHandler()
            import('/lua/ui/lobby/lobby.lua').ReturnToMenu(false)
        end, 'danger', { width = 165 })
        L.AtRightIn(yes, box, 24)
        L.AtBottomIn(yes, box, 20)
    end
    local back = Theme.Button(panel, 'Return to lobby', Back, 'primary', { width = 152 })
    L.AtRightTopIn(back, panel, 24, 14)
    local close = Theme.Button(panel, 'Close lobby', function() Confirm(nil) end, 'danger', { width = 122 })
    L.AtRightTopIn(close, panel, 186, 14)

    local list, join
    local function Select(game)
        local why = game and Cards.WhyNotJoinable(game, FafOnline_Status())
        join:SetEnabled(game ~= nil and not why)
        Theme.SetText(detail, why or (game and (game.password and 'Password required after leaving your room.' or
            'Joining closes your current room.') or 'Select a game to see if you can join.'))
    end
    list = Widgets.VirtualList(panel, {
        { 'Game', 0.35, function(g) return (g.password and '[Private] ' or '') .. g.title end },
        { 'Map', 0.26, function(g) return Cards.MapName(g.map) end },
        { 'Host', 0.18, function(g) return g.host end },
        { 'Players', 0.11, function(g) return Cards.Seats(g) .. '/' .. g.maxPlayers end },
        { 'Mod', 0.10, function(g) return g.featuredMod end },
    }, Select)
    L.AtLeftTopIn(list, panel, 24, 114)
    L.AtRightIn(list, panel, 24)
    L.AtBottomIn(list, panel, 72)
    join = Theme.Button(panel, 'Join game', function()
        local game = list:Selected()
        if game then Confirm(game) end
    end, 'primary', { width = 160 })
    L.AtRightIn(join, panel, 24)
    L.AtBottomIn(join, panel, 18)

    local previous, lastPoll
    local function Refresh()
        local now = GetSystemTimeSeconds()
        if lastPoll and now - lastPoll < 1 then return end
        lastPoll = now
        local info = api.GameInfo()
        if not info or not info.PlayerOptions or not info.PlayerOptions.pairs then return end
        local names, changes, seats = {}, {}, 0
        local function Track(player)
            if player.Human ~= false and player.PlayerName then
                names[player.PlayerName] = true
            end
        end
        for _, player in info.PlayerOptions:pairs() do
            seats = seats + 1
            Track(player)
        end
        for _, observer in info.Observers:pairs() do Track(observer) end
        if previous then
            for name in pairs(names) do
                if not previous[name] then table.insert(changes, name .. ' joined') end
            end
            for name in pairs(previous) do
                if not names[name] then table.insert(changes, name .. ' left') end
            end
        end
        if not previous or changes[1] then
            Theme.SetText(notice, changes[1] and table.concat(changes, '  /  ') or 'Player arrivals and departures will appear here.')
        end
        previous = names
        Theme.SetText(heading, 'Hosting  ' .. seats .. '/' .. api.NumSlots() .. '   ' .. (view.title.shown or ''))
        local status = FafOnline_Status()
        local games, listed = {}, false
        if status.lobby == 'signedin' then
            for _, game in ipairs(FafOnline_Games()) do
                if game.uid == status.matchGame then
                    listed = game.state == 'open'
                elseif game.state == 'open' then
                    game.key = game.uid
                    table.insert(games, game)
                end
            end
        end
        table.sort(games, function(a, b)
            if a.players ~= b.players then return a.players > b.players end
            return a.uid < b.uid
        end)
        Theme.SetColor(summary, listed and C.muted or C.warn)
        Theme.SetText(summary, status.lobby ~= 'signedin' and 'Disconnected from FAF. Game list unavailable.' or
            ((listed and 'Your room is listed' or 'Your room is missing from the FAF list') ..
            '   /   Other open games: ' .. table.getn(games)))
        list:SetItems(games)
        Select(list:Selected())
    end
    cover.RefreshGames = Refresh
    Refresh()
end
