-- The launcher's Chat page: FAF's chat (the engine's FafChat_* functions: IRC over a WebSocket to the FAF server's
-- chat, signed in with the player's FAF sign-in). Channels on the left, the chosen channel's lines in the middle, who
-- is in it on the right, and a line to write in. The chat starts when the player asks for it the first time (it joins
-- #aeolus under their FAF name); after that, each time the page shows.

local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local Group = import('/lua/maui/group.lua').Group
local Prefs = import('/lua/user/prefs.lua')
local Theme = import('/scfa/modules/lua/ui/launcher/theme.lua')
local Lang = import('/scfa/modules/lua/ui/launcher/lang.lua')
local T = Lang.T
EngineSays = Lang.EngineSays
local Mark = Lang.Mark
local Widgets = import('/scfa/modules/lua/ui/launcher/widgets.lua')
local Servers = import('/scfa/modules/lua/ui/launcher/servers.lua')
local People = import('/scfa/modules/lua/ui/launcher/people.lua')
local C = Theme.Colors
local Scale = Theme.Scale

local kKeep = 400 -- lines kept per channel on the page
local kAutoStart = 'scfa_chat_auto'
local kClosedPref = 'scfa_chat_closed_groups'

-- The groups of who is in the channel, in their order, and their titles.
local kGroups = { { 'you', Mark('You') }, { 'moderators', Mark('Moderators') }, { 'friends', Mark('Friends') },
    { 'clan', Mark('Your clan') }, { 'players', Mark('Players') }, { 'foes', Mark('Foes') } }

local function Available()
    return rawget(_G, 'FafChat_Status') ~= nil
end

--- "14:05" in this computer's time from the server's time, or ''.
local function Clock(iso)
    if not iso or iso == '' or not rawget(_G, 'FafLibrary_LocalTime') then
        return ''
    end
    local text = FafLibrary_LocalTime(iso) or ''
    local _, _, clock = string.find(text, '(%d+:%d+)$')
    return clock or ''
end

--- A nick without its channel prefix (@ for operators, + for voice).
local function Bare(nick)
    return (string.gsub(nick or '', '^[@%+%%~&]+', ''))
end

--- The group of a nick (with its channel prefix). A foe is a foe whatever else he is.
local function GroupOf(nick, login, me, roster)
    if login == me then
        return 'you'
    elseif roster.foes[login] then
        return 'foes'
    elseif string.find(nick, '^[@%%~&]') then
        return 'moderators'
    elseif roster.friends[login] then
        return 'friends'
    elseif roster.clan[login] then
        return 'clan'
    end
    return 'players'
end

--- The rows of who is in a channel: each group's heading with how many are in it, then its players by name, unless it
--- is closed. `users`: nicks with their channel prefix. Friends online elsewhere in FAF are there too, greyed
--- (`away`): to see what they play. `filter`: only names with it in them, closed groups open.
function RosterRows(users, me, roster, closed, filter)
    filter = string.lower(filter or '')
    local groups, here = {}, {}
    local function Add(key, login, group, away)
        local low = string.lower(login)
        if filter == '' or string.find(low, filter, 1, true) then
            groups[group] = groups[group] or {}
            table.insert(groups[group], { key = key, login = login, low = low, away = away })
        end
    end
    for _, nick in users do
        local login = Bare(nick)
        here[login] = true
        Add(nick, login, GroupOf(nick, login, me, roster))
    end
    for login, _ in roster.friends do
        if not here[login] and login ~= me then
            Add(login, login, 'friends', true)
        end
    end
    local rows = {}
    for _, group in kGroups do
        local players = groups[group[1]]
        if players then
            local open = filter ~= '' or not closed[group[1]]
            table.insert(rows, { key = '#' .. group[1], group = group[1], title = group[2], open = open,
                count = table.getn(players) })
            if open then
                table.sort(players, function(a, b)
                    if (a.away or false) ~= (b.away or false) then
                        return not a.away
                    elseif a.low == b.low then
                        return a.key < b.key
                    end
                    return a.low < b.low
                end)
                for _, player in players do
                    table.insert(rows, player)
                end
            end
        end
    end
    return rows
end

function Build(launcher, page)
    local view = { channel = nil, lines = {}, seen = {}, unread = {}, atBottom = true }
    launcher.chatView = view

    local low = Theme.Low()
    local top = page.Top
    view.subtitle = Theme.Text(page, '', 13, C.subtle)
    if low then
        view.subtitle.Right:Set(page.Right)
        LayoutHelpers.AtVerticalCenterIn(view.subtitle, launcher.chatStrip)
    else
        local title = Theme.Title(page, T('Chat'), 24)
        LayoutHelpers.AtLeftTopIn(title, page, 0, 6)
        view.subtitle.Left:Set(function() return title.Right() + Scale(24) end)
        view.subtitle.Bottom:Set(function() return title.Bottom() - Scale(3) end)
        local divider = Theme.Rect(page, C.line)
        divider.Left:Set(page.Left)
        divider.Right:Set(page.Right)
        divider.Top:Set(function() return title.Bottom() + Scale(14) end)
        divider.Height:Set(1)
        divider.Width:Set(function() return divider.Right() - divider.Left() end)
        divider:DisableHitTest()
        top = function() return divider.Bottom() + Scale(16) end
    end

    local body = Group(page)
    body.Left:Set(page.Left)
    body.Right:Set(page.Right)
    body.Top:Set(top)
    body.Bottom:Set(page.Bottom)
    Theme.SizeFromEdges(body)
    view.body = body

    -- Channels: the joined ones, with how many new lines each has; a field joins another.
    local channels = Group(body)
    channels.Left:Set(body.Left)
    channels.Top:Set(body.Top)
    channels.Bottom:Set(body.Bottom)
    LayoutHelpers.SetWidth(channels, low and 170 or 210)
    channels.Right:Set(function() return channels.Left() + channels.Width() end)
    channels.Height:Set(function() return channels.Bottom() - channels.Top() end)
    view.channelList = Widgets.VirtualList(channels, {
        { Mark('Channels'), 1.0, function(item)
            local private = string.sub(item.key, 1, 1) ~= '#' and string.sub(item.key, 1, 1) ~= '&'
            return item.key .. (private and ('  - ' .. T('private')) or '') ..
                ((view.unread[item.key] or 0) > 0 and ('  (' .. view.unread[item.key] .. ')') or '')
        end },
    }, function(item)
        view:Choose(item.key)
    end)
    view.channelList.Left:Set(channels.Left)
    view.channelList.Right:Set(channels.Right)
    view.channelList.Top:Set(channels.Top)
    view.channelList.Bottom:Set(function() return channels.Bottom() - Scale(48) end)
    Theme.SizeFromEdges(view.channelList)
    view.joinField = Theme.TextField(channels, low and 170 or 210, T('Join a channel'), 'plus', 40)
    view.joinField.Left:Set(channels.Left)
    view.joinField.Top:Set(function() return channels.Bottom() - Scale(34) end)
    view.joinField.edit.OnEnterPressed = function(self, text)
        if text and text ~= '' then
            local ok, why = FafChat_Join(text)
            view.notice = ok and T('Joining %s...', text) or EngineSays(why)
            view.joinField.edit:SetText('')
        end
        return true
    end

    -- Who is in the chosen channel, in groups, with the game each one is in; a name opens the player's profile, a
    -- right click what else can be done.
    local users = Group(body)
    users.Right:Set(body.Right)
    users.Top:Set(body.Top)
    users.Bottom:Set(body.Bottom)
    -- Wide enough for a flag, the picture FAF gave the player, a clan tag, a name of 16 letters, FAF's longest, and the
    -- game's icon and map.
    LayoutHelpers.SetWidth(users, low and 190 or 312)
    users.Left:Set(function() return users.Right() - users.Width() end)
    users.Height:Set(function() return users.Bottom() - users.Top() end)
    view.userFilter = Theme.TextField(users, low and 190 or 312, T('Find a player by name'), 'search', 40)
    LayoutHelpers.AtLeftTopIn(view.userFilter, users, 0, 0)
    view.userFilter:OnChange(function()
        view.userList:ResetScroll()
        view:PaintUsers(true)
    end)
    view.userList = Widgets.VirtualList(users, {
        { Mark('In the channel'), low and 0.85 or 0.80, function(item)
            return { login = item.login, color = item.away and C.subtle or nil }
        end, kind = 'player', cut = true },
        { '', low and 0.15 or 0.20, function(item) return People.GameCell(item.login) end, kind = 'game',
            least = low and 30 or 74 },
    }, function(item, double, row, context)
        if item.group then
            view.closedGroups[item.group] = item.open or nil
            Prefs.SetToCurrentProfile(kClosedPref, view.closedGroups)
            view:PaintUsers(true)
        elseif not context then
            launcher:ShowProfile(item.login)
        end
    end, { ringBuffer = true, sort = false,
        section = function(item)
            return item.group and { text = T(item.title) .. ' (' .. item.count .. ')', open = item.open } or nil
        end,
        onContext = function(item, row, event)
            if not item.group then
                People.Menu(launcher, row, item.login, event)
            end
        end,
        onHover = function(item, row)
            if not launcher.topTip then
                return
            end
            local text = item and not item.group and People.GameText(item.login)
            if text then
                launcher.topTip:Say(text, C.text, row)
            else
                launcher.topTip:Quiet()
            end
        end })
    view.userList.Left:Set(users.Left)
    view.userList.Right:Set(users.Right)
    view.userList.Top:Set(function() return view.userFilter.Bottom() + Scale(8) end)
    view.userList.Bottom:Set(users.Bottom)
    local closedGroups = Prefs.GetFromCurrentProfile(kClosedPref)
    view.closedGroups = type(closedGroups) == 'table' and closedGroups or {}
    Theme.SizeFromEdges(view.userList)

    -- The lines, the topic over them, and the line to write in.
    local middle = Theme.Panel(body, C.panel, C.line)
    local gap = low and 12 or 20
    middle.Left:Set(function() return channels.Right() + Scale(gap) end)
    middle.Right:Set(function() return users.Left() - Scale(gap) end)
    middle.Top:Set(body.Top)
    middle.Bottom:Set(function() return body.Bottom() - Scale(48) end)
    view.middle = middle
    view.topic = Theme.Cell(middle, 12, C.subtle)
    view.topic.Left:Set(function() return middle.Left() + Scale(18) end)
    view.topic.Right:Set(function() return middle.Right() - Scale(18) end)
    view.topic.Top:Set(function() return middle.Top() + Scale(10) end)
    view.document = Widgets.TextView(middle)
    view.document.Left:Set(function() return middle.Left() + Scale(18) end)
    view.document.Right:Set(function() return middle.Right() - Scale(12) end)
    view.document.Top:Set(function() return middle.Top() + Scale(32) end)
    view.document.Bottom:Set(function() return middle.Bottom() - Scale(10) end)
    Theme.SizeFromEdges(view.document)
    view.input = Theme.TextField(body, 400, T('Write to the channel'), 'chat', 400)
    view.input.Left:Set(middle.Left)
    view.input.Right:Set(function() return middle.Right() - Scale(130) end)
    view.input.Width:Set(function() return view.input.Right() - view.input.Left() end)
    view.input.Top:Set(function() return body.Bottom() - Scale(34) end)
    view.input.edit.OnEnterPressed = function(self, text)
        view:Send(text)
        return true
    end
    view.sendButton = Theme.Button(body, T('Send'), function() view:Send(view.input.edit:GetText()) end, 'primary',
        { width = 120, icon = 'arrowRight' })
    view.sendButton.Right:Set(middle.Right)
    view.sendButton.Top:Set(view.input.Top)

    -- Before the chat starts (and when it fails): what it does, and the button that starts it.
    local intro = Theme.Panel(body, C.panel, C.line)
    LayoutHelpers.SetDimensions(intro, 560, 220)
    LayoutHelpers.AtCenterIn(intro, body)
    Theme.Brackets(intro, C.accent, true)
    view.intro = intro
    local introHead = Theme.Title(intro, T('FAF chat'), 18)
    LayoutHelpers.AtHorizontalCenterIn(introHead, intro)
    LayoutHelpers.AtTopIn(introHead, intro, 26)
    view.introText = Theme.Paragraph(intro, 13, C.muted)
    view.introText.centered = true
    view.introText.Left:Set(function() return intro.Left() + Scale(30) end)
    view.introText.Right:Set(function() return intro.Right() - Scale(30) end)
    view.introText.Top:Set(function() return intro.Top() + Scale(70) end)
    view.startButton = Theme.Button(intro, T('Join the chat'), function() view:Start() end, 'primary',
        { width = 220, icon = 'chat' })
    LayoutHelpers.AtHorizontalCenterIn(view.startButton, intro)
    LayoutHelpers.AtBottomIn(view.startButton, intro, 26)

    ----------------------------------------------------------------------------------------------------------------

    function view:Start()
        local ok, why = FafChat_Start()
        if ok then
            Prefs.SetToCurrentProfile(kAutoStart, true)
            self.notice = nil
        else
            self.notice = T("The chat didn't start: %s.", EngineSays(why))
        end
        self:Refresh()
    end

    function view:Send(text)
        if not self.channel or not text or text == '' then
            return
        end
        local ok, why = FafChat_Say(self.channel, text)
        if ok then
            self.input.edit:SetText('')
            self.atBottom = true
        else
            self.notice = EngineSays(why)
        end
        self:Refresh()
    end

    --- A private conversation with `nick`, opened and shown (FafChat_Private; Leave closes it).
    function view:OpenPrivate(nick)
        if rawget(_G, 'FafChat_Private') and nick and nick ~= '' then
            FafChat_Private(nick)
            self:Choose(nick)
        end
    end

    function view:Choose(channel)
        self.channel = channel
        self.unread[channel] = 0
        self.atBottom = true
        self.shownFor = nil
        self:Refresh()
    end

    --- New lines of every joined channel since the last look; unread counts for the ones not shown.
    function view:Take(channels)
        for _, channel in channels do
            local from = self.seen[channel] or 0
            local got = FafChat_Lines(channel, from)
            local lines = self.lines[channel] or {}
            for _, line in got.lines or {} do
                table.insert(lines, line)
                if channel ~= self.channel and not line.history and not line.self then
                    self.unread[channel] = (self.unread[channel] or 0) + 1
                end
            end
            while table.getn(lines) > kKeep do
                table.remove(lines, 1)
            end
            self.lines[channel] = lines
            if got.total ~= from then
                self.changed = self.changed or channel == self.channel
            end
            self.seen[channel] = got.total or from
        end
    end

    --- The chosen channel's lines as the text view's blocks: "14:05  Name: text", one's own in the accent colour.
    function view:Blocks()
        local blocks = {}
        local lastHistory = nil
        for _, line in self.lines[self.channel] or {} do
            if lastHistory and not line.history then
                table.insert(blocks, { style = 'chatEvent', text = T('- earlier lines above -') })
            end
            lastHistory = line.history
            local clock = Clock(line.time)
            local head = (clock ~= '' and (clock .. '  ') or '')
            if line.event then
                table.insert(blocks, { style = 'chatEvent', text = head .. line.from .. ' ' .. line.text })
            elseif line.action then
                table.insert(blocks, { style = line.self and 'chatSelf' or 'chat', text = head .. '* ' .. line.from ..
                    ' ' .. line.text })
            else
                table.insert(blocks, { style = line.self and 'chatSelf' or 'chat', text = head .. line.from .. ':  ' ..
                    line.text })
            end
        end
        if table.getn(blocks) == 0 then
            table.insert(blocks, { style = 'chatEvent', text = T('No lines yet.') })
        end
        return blocks
    end

    --- The list of who is in the channel, made again when somebody came or went, a friend did, or `again`; painted
    --- every 2 seconds, as games begin and the lobby's facts about a player can come late.
    function view:PaintUsers(again)
        local roster = People.Roster()
        if not again and self.paintedRoster == roster.revision then
            return
        end
        self.paintedRoster = roster.revision
        if again or self.relations ~= roster.relations then
            self.relations = roster.relations
            self.people = RosterRows(self.rawUsers or {}, self.me, roster, self.closedGroups,
                self.userFilter.edit:GetText())
        end
        self.userList:SetItems(self.people)
    end

    function view:Refresh()
        if not Available() then
            Theme.SetText(self.subtitle, T('This build has no chat.'))
            return
        end
        local status = FafChat_Status()
        local online = launcher.lastStatus or {}
        local server = Servers.IsTest(online.server) and T("FAF test server's chat") or T("FAF's chat")
        local joined = status.state == 'joined'
        if online.signIn ~= 'signedin' then
            self.autoTried = nil -- signed out (#596): the next account's sign-in joins the chat by itself again
        end
        if not joined and status.state ~= 'connecting' and Prefs.GetFromCurrentProfile(kAutoStart) and
            online.signIn == 'signedin' and not self.autoTried then
            self.autoTried = true -- once a showing; a failure waits for the button
            FafChat_Start()
            status = FafChat_Status()
        end
        Theme.SetText(self.subtitle, joined and T('%s as %s', server, status.nick) or server)
        for _, control in { self.channelList, self.joinField, self.userFilter, self.userList, self.middle, self.input, self.sendButton } do
            Theme.SetVisible(control, joined)
        end
        Theme.SetVisible(self.intro, not joined)
        if not joined then
            local text
            if online.signIn ~= 'signedin' then
                text = T('Sign in to FAF on the Multiplayer page first; the chat signs in with the same account.')
            elseif status.state == 'connecting' then
                text = T('Signing in to %s...', server)
            elseif status.state == 'failed' then
                text = T('The chat failed: %s. Join the chat tries again.', EngineSays(status.message))
            else
                text = T('Talk with other players in %s. Joining signs you in under your FAF name and joins ' ..
                    "#aeolus, FAF's main channel; other channels are one name away.", server)
            end
            if self.notice then
                text = text .. '  ' .. self.notice
            end
            if self.introShown ~= text then
                self.introShown = text
                self.introText:SetText(text, status.state == 'failed' and C.bad or C.muted)
            end
            self.startButton:SetEnabled(online.signIn == 'signedin' and status.state ~= 'connecting')
            return
        end
        local channels = status.channels or {}
        -- The chosen channel, or the first one when it was left (or none was chosen yet).
        local still = false
        for _, channel in channels do
            still = still or channel == self.channel
        end
        if not still then
            self.channel = channels[1]
            self.shownFor = nil
        end
        self:Take(channels)
        local items = {}
        for _, channel in channels do
            table.insert(items, { key = channel })
        end
        self.channelList.selectedKey = self.channel or false
        self.channelList:SetItems(items)
        local info = self.channel and FafChat_Channel(self.channel) or { users = {} }
        Theme.SetText(self.topic, info.topic ~= '' and info.topic or (self.channel or ''))
        local users = info.users or {}
        local userCount = table.getn(users)
        local usersChanged = self.sortedChannel ~= self.channel or not self.rawUsers or
            table.getn(self.rawUsers) ~= userCount
        if not usersChanged then
            for i = 1, userCount do
                if self.rawUsers[i] ~= users[i] then
                    usersChanged = true
                    break
                end
            end
        end
        if usersChanged then
            self.sortedChannel = self.channel
            self.rawUsers = users -- the engine's answer is a new table each time
        end
        self.me = status.nick
        self:PaintUsers(usersChanged)
        self.userFilter:Refresh()
        if self.changed or self.shownFor ~= self.channel then
            self.changed = false
            self.shownFor = self.channel
            -- Following the newest lines unless the player scrolled up to read.
            local document = self.document
            local wasAtBottom = self.atBottom or document:AtEnd()
            document:SetBlocks(self:Blocks())
            if wasAtBottom then
                document:ScrollToEnd()
            end
            self.atBottom = false
        end
    end

    return view
end
