-- The live room stays underneath the main menu. Its player count comes from FAF's
-- local slots, independent of launcher filters and the server listing's refresh rate.
local Theme = import('/scfa/modules/lua/ui/launcher/theme.lua')
local Widgets = import('/scfa/modules/lua/ui/launcher/widgets.lua')
local UI = import('/scfa/modules/lua/ui/core/ui.lua')
local Cards = import('/scfa/modules/lua/ui/launcher/gamecards.lua')
local Launcher = import('/scfa/modules/lua/ui/launcher/launcher.lua')
local Escape = import('/lua/ui/dialogs/eschandler.lua')
local Group = import('/lua/maui/group.lua').Group
local L = import('/lua/maui/layouthelpers.lua')
local C = Theme.Colors
local Scale = Theme.Scale

local function Line(panel, top, size, color, right)
    local label = Theme.Cell(panel, size, color, true)
    L.AtLeftTopIn(label, panel, 24, top)
    L.AtRightIn(label, panel, right or 24)
    return label
end

local function CheckSwitch(target)
    local status = FafOnline_Status()
    if status.lobby ~= 'signedin' or status.match ~= 'running' then
        return 'Disconnected from FAF. Your room may no longer be listed.'
    end
    local game = Launcher.FindListedGame(target.uid, target.server)
    if not game or (not target.server and game.uid == status.matchGame) then
        return 'That game is no longer available.'
    end
    return Cards.WhyNotJoinable(game, status)
end

function Open(view)
    local api = view.api
    if api.IsSinglePlayer() or view.browser then return end
    local hosting = api.IsHost()
    local leaveLabel = hosting and 'Close lobby' or 'Leave lobby'
    Theme.ReleaseTextFields()
    local cover = Theme.Rect(view.root, C.rail)
    L.FillParent(cover, view.root)
    Theme.SizeFromEdges(cover)
    cover.Depth:Set(function() return view.root.Depth() + 500 end)
    cover.HandleEvent = function() return true end
    view.browser = cover

    local root = Group(cover, 'hosted launcher')
    L.AtLeftTopIn(root, cover, 0, 60)
    L.AtRightIn(root, cover, 0)
    L.AtBottomIn(root, cover, 0)
    Theme.SizeFromEdges(root)
    root.Depth:Set(function() return cover.Depth() + 1 end)
    local heading = Line(cover, 8, 15, C.accent, 410)
    local notice = Line(cover, 32, 13, C.text, 410)
    local confirmation
    local function Detach()
        if view.browser == cover then
            view.browser = nil
            Escape.PopEscapeHandler()
        end
    end
    local function Back()
        if view.browser ~= cover then return end
        Detach()
        Theme.ReleaseTextFields()
        cover:Destroy()
    end
    cover.Back = Back
    local function Cancel()
        if confirmation and not IsDestroyed(confirmation) then
            confirmation:Destroy()
        end
        confirmation = nil
    end
    -- Esc closes the confirmation, else returns to the room. FAF's chat line, which keeps the keyboard, calls it too.
    local function OnEscape()
        if confirmation then Cancel() else Back() end
        return true
    end
    cover.Escape = OnEscape
    Escape.PushEscapeHandler(OnEscape)
    -- A UI scale change can rebuild the room without a click on Return.
    cover.OnDestroy = Detach
    local function Confirm(game)
        if confirmation then return end
        local width = Widgets.FrameUnits()
        local action = hosting and 'Close your lobby' or 'Leave this lobby'
        local function Leave()
            if view.browser ~= cover or api.IsHost() ~= hosting then return end
            if game then
                local target = { uid = game.uid, server = game.source == 'server' }
                local why = CheckSwitch(target)
                if why then
                    Cancel()
                    Widgets.Message(cover, hosting and 'Still hosting' or 'Still in the lobby', why)
                    return
                end
                target.at = GetSystemTimeSeconds()
                SetFrontEndData('scfaHostedRoomJoin', target)
            end
            Back()
            -- FAF's confirmed Exit: its room handler goes, and under /gpgnet the engine closes the room through
            -- lobby.ReturnToMenu once; calling ReturnToMenu here as well ran it twice.
            Escape.PopEscapeHandler()
            if HasCommandLineArg('/gpgnet') then
                Escape.SafeQuit()
            else
                import('/lua/ui/lobby/lobby.lua').ReturnToMenu(false)
            end
        end
        local function Said(top, size, color, text)
            return { 'text', text = text, size = size, color = color, bold = true, at = { left = 24, top = top, right = 24 } }
        end
        confirmation = UI.Dialog(cover, { width = math.min(540, width - 24), height = 186, children = {
            Said(20, 17, C.text, action .. (game and ' and switch games?' or '?')),
            Said(54, 13, C.warn, hosting and 'Everyone in your room will be disconnected.' or
                'Only you will leave. The host and other players will stay.'),
            Said(78, 13, C.text, game and ('Join ' .. game.title .. ' hosted by ' .. game.host) or
                'You will return to the main menu.'),
            { 'button', label = 'Cancel', kind = 'ghost', width = 110, at = { left = 24, bottom = 20 }, onClick = Cancel },
            { 'button', label = game and (hosting and 'Close and join' or 'Leave and join') or leaveLabel, kind = 'danger',
                width = 165, at = { right = 24, bottom = 20 }, onClick = Leave },
        } })
        -- Esc reaches Widgets.CloseNewest first, which calls this instead of destroying the dialog behind our back.
        confirmation.Close = Cancel
    end
    local back = Theme.Button(cover, 'Return to Lobby', Back, 'primary', { width = 232, icon = 'arrowLeft' })
    L.AtRightTopIn(back, cover, 24, 12)
    local close = Theme.Button(cover, leaveLabel, function() Confirm(nil) end, 'danger', { width = 128 })
    L.AtRightTopIn(close, cover, 268, 12)

    local previous, lastCount
    local function Refresh()
        local info = api.GameInfo()
        if not info or not info.PlayerOptions or not info.PlayerOptions.pairs then return end
        local names, changes, humans = {}, {}, 0
        for _, player in info.PlayerOptions:pairs() do
            if player.Human then
                humans = humans + 1
                names[player.PlayerName] = true
            end
        end
        for _, observer in info.Observers:pairs() do
            if observer.PlayerName then names[observer.PlayerName] = true end
        end
        if previous then
            for name in pairs(names) do
                if not previous[name] then table.insert(changes, name .. ' joined') end
            end
            for name in pairs(previous) do
                if not names[name] then table.insert(changes, name .. ' left') end
            end
        end
        if not previous or changes[1] then
            local hint = hosting and 'Your lobby stays open while you browse.' or
                'You stay connected. The host can start the game while you browse.'
            Theme.SetText(notice, changes[1] and table.concat(changes, '  /  ') or hint)
        end
        previous = names
        local count = humans .. '/' .. api.NumSlots()
        if count ~= lastCount then
            lastCount = count
            back:SetLabel('Return to Lobby (' .. count .. ')')
        end
        local connected = FafOnline_Status().lobby == 'signedin'
        local listed = view.match and view.match.state == 'open'
        Theme.SetColor(heading, connected and listed and C.accent or C.warn)
        local role = hosting and 'Hosting' or 'In lobby'
        Theme.SetText(heading, (not connected and 'Disconnected from FAF' or listed and role or 'Not listed on FAF')
            .. '   ' .. (view.title.shown or ''))
    end
    cover.RefreshGames = Refresh
    local ok, why = pcall(Launcher.OpenHostedMenu, root, Back, Confirm)
    if not ok then
        Back()
        WARN('Hosted launcher: ' .. tostring(why))
        Widgets.Message(view.root, 'Main menu unavailable', 'Your lobby is still open.')
        return
    end
    Refresh()
end
