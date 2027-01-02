-- Who the players online are to this one (friend, foe, clan member), which game each of them is in, and what can be done
-- with a player: the same menu for a name in the chat and the same buttons in the profile. All of it is from FAF's
-- lobby (the engine's FafOnline_Roster, FafOnline_Player).

local Theme = import('/scfa/modules/lua/ui/launcher/theme.lua')
local Lang = import('/scfa/modules/lua/ui/launcher/lang.lua')
local T = Lang.T
local EngineSays = Lang.EngineSays
local Widgets = import('/scfa/modules/lua/ui/launcher/widgets.lua')
local C = Theme.Colors

local kPollSeconds = 2 -- hundreds of games: read once for everybody who asks within that time
local kLiveDelay = 300 -- a live replay opens that many seconds after the game's start, as in Replays

local kLooks = {
    hosting = { 'crown', C.gold },
    lobby = { 'hourglass', C.accent },
    playing = { 'play', C.good },
}

local roster = { at = false, friends = {}, foes = {}, clan = {}, games = {}, revision = 0, relations = 0 }

--- Every player in a game by login: { state = 'hosting', 'lobby' or 'playing', game }. Who plays and already waits in
--- another lobby is in that one: FAF lists a game's players until it ends, also those who left it.
function GamesByLogin(games)
    local byLogin = {}
    for _, playing in { true, false } do
        for _, game in games do
            if (game.state == 'playing') == playing then
                for _, login in game.logins or {} do
                    byLogin[login] = { state = playing and 'playing' or 'lobby', game = game }
                end
                if not playing and game.host and game.host ~= '' then
                    byLogin[game.host] = { state = 'hosting', game = game }
                end
            end
        end
    end
    return byLogin
end

--- Whether two sets of logins hold the same ones.
local function Same(left, right)
    for login, _ in left do
        if not right[login] then
            return false
        end
    end
    for login, _ in right do
        if not left[login] then
            return false
        end
    end
    return true
end

--- FAF's lobby asked again when the last answer is old (or `now`). The answer: friends, foes and clan by login, games
--- by login, a revision that grows with each new answer, and relations, which grows when one of the three changed.
function Roster(now)
    local time = GetSystemTimeSeconds()
    if now or not roster.at or time - roster.at >= kPollSeconds or time < roster.at then
        local told = rawget(_G, 'FafOnline_Roster') and FafOnline_Roster() or {}
        local before = roster
        roster = { at = time, friends = told.friends or {}, foes = told.foes or {}, clan = told.clan or {},
            games = GamesByLogin(told.games or {}), revision = before.revision + 1, relations = before.relations }
        if not (Same(before.friends, roster.friends) and Same(before.foes, roster.foes) and
            Same(before.clan, roster.clan)) then
            roster.relations = before.relations + 1
        end
    end
    return roster
end

--- The game `login` is in ({ state, game }), or nil.
function GameOf(login)
    return Roster().games[login or '']
end

--- The same for a list's column of kind 'game': icon, colour and map.
function GameCell(login)
    local now = GameOf(login)
    if not now then
        return nil
    end
    local look = kLooks[now.state]
    return { look[1], look[2], map = now.game.map }
end

--- What the player does in words: "Hosting: title - map", and its colour; nil in no game.
function GameText(login)
    local now = GameOf(login)
    if not now then
        return nil
    end
    local where = now.game.title
    local map = Widgets.MapTitle(now.game.map)
    if map and map ~= '' then
        where = where .. '  -  ' .. map
    end
    local color = kLooks[now.state][2]
    if now.state == 'hosting' then
        return T('Hosting: %s', where), color
    elseif now.state == 'lobby' then
        return T('In the lobby of %s: %s', now.game.host, where), color
    end
    local seconds = now.game.playingSeconds
    if seconds then
        return T('Playing for %d min: %s', math.floor(seconds / 60), where), color
    end
    return T('Playing: %s', where), color
end

------------------------------------------------------------------------------------------------------------------------
-- What can be done with a player.

--- What came of it, where the player sees it from any page.
local function Say(launcher, title, text)
    if launcher.notify and launcher.notify.Toast then
        launcher.notify:Toast({ kind = 'friend', title = title, text = text or '' })
    else
        LOG('LAUNCHER: ' .. title .. ': ' .. tostring(text))
    end
end

--- Friend or foe (`kind`) on or off, through FAF's lobby.
function SetRelation(launcher, kind, id, login, on)
    local set = kind == 'friend' and rawget(_G, 'FafOnline_SetFriend') or rawget(_G, 'FafOnline_SetFoe')
    if not set then
        return
    end
    local ok, why = set(id, on)
    local said
    if kind == 'friend' then
        said = on and T('%s is now a friend.', login) or T('%s is no longer a friend.', login)
    else
        said = on and T('%s is now a foe.', login) or T('%s is no longer a foe.', login)
    end
    Say(launcher, login, ok and said or T("FAF's lobby didn't take it: %s", EngineSays(why)))
    Roster(true)
end

--- Whether the player with that FAF id is a friend, and a foe; also one who is offline.
function Relation(id)
    local social = id and rawget(_G, 'FafOnline_Social') and FafOnline_Social() or {}
    return (social.friends or {})[tostring(id)] or false, (social.foes or {})[tostring(id)] or false
end

--- A private conversation in the chat.
function Message(launcher, login)
    launcher:ShowPage('chat')
    if launcher.chatView then
        launcher.chatView:OpenPrivate(login)
    end
end

--- Whether a private message reaches anybody: this player is in the chat.
function CanMessage()
    return rawget(_G, 'FafChat_Status') ~= nil and FafChat_Status().state == 'joined'
end

--- What can be done about the game `login` is in: its key ('join', 'watch'), words for it and what it does; nil when
--- there is none, and for a game that only its own players may see.
function GameAction(launcher, login)
    local now = GameOf(login)
    if not now or launcher.hosted or now.game.visibility == 'friends' and not Roster().friends[now.game.host] then
        return nil
    end
    local uid = now.game.uid
    if now.state ~= 'playing' then
        return 'join', T('Join game'), function() launcher:JoinListed(uid) end
    end
    if now.game.visibility ~= 'public' or not rawget(_G, 'FafOnline_LiveReplay') then
        return nil
    end
    local wait = kLiveDelay - (now.game.playingSeconds or 0)
    if wait > 0 then
        -- The Live page counts down to it, with the game picked.
        return 'watch', T('Watch in %d min', math.ceil(wait / 60)), function() launcher:WatchLiveReplay(uid) end
    end
    return 'watch', T('Watch live'), function() launcher:WatchLiveReplay(uid) end
end

--- What the menu on a player's name offers: { label, glyph, line, act }, in the order shown. From the player's profile:
--- `profile` (its id for one who is offline, and its Close before what shows another page).
function MenuItems(launcher, login, profile)
    local facts = Widgets.PlayerFacts(login)
    local status = launcher.lastStatus or {}
    local own = status.login and string.lower(status.login) == string.lower(login)
    local items = {}
    local function Add(label, glyph, act, line)
        table.insert(items, { label, glyph = glyph, act = act, line = line and table.getn(items) > 0 })
    end
    local function Leaving(act)
        return function()
            if profile then
                profile:Close()
            end
            act()
        end
    end
    if not profile then
        Add(T('View profile'), 'user', function() launcher:ShowProfile(login) end)
    end
    if not own and CanMessage() then
        Add(T('Message'), 'chat', Leaving(function() Message(launcher, login) end))
    end
    if not own then
        local kind, label, act = GameAction(launcher, login)
        if kind then
            Add(label, kind == 'join' and 'arrowRight' or 'tv', Leaving(act))
        end
    end
    Add(T('Replays'), 'replays', Leaving(function() launcher:ShowReplaysOf(login) end))
    -- The rest needs the player's FAF id, which the lobby tells of those online.
    local id = facts.id or profile and profile.player and profile.player.id
    if not own and id and status.lobby == 'signedin' then
        local friend, foe = Relation(id)
        Add(friend and T('Remove friend') or T('Add friend'), 'userCheck', function()
            SetRelation(launcher, 'friend', id, login, not friend)
        end, true)
        Add(foe and T('Remove foe') or T('Add foe'), 'userX', function()
            SetRelation(launcher, 'foe', id, login, not foe)
        end)
        if facts.id and rawget(_G, 'FafOnline_PartyInvite') then
            Add(T('Invite to party'), 'users', function()
                local ok, why = FafOnline_PartyInvite(facts.id)
                Say(launcher, login, ok and T('Invited %s to your party; Matchmaking shows it.', login) or
                    T('Not invited: %s', EngineSays(why)))
            end)
        end
        Add(T('Report'), 'flag', function()
            import('/scfa/modules/lua/ui/launcher/report.lua').Open(launcher, { id = id, login = login })
        end)
    end
    Add(T('Copy name'), 'copy', function() CopyToClipboard(login) end, true)
    return items
end

--- The menu on a player's name, at the mouse (`event`) or under `anchor`.
function Menu(launcher, anchor, login, event, profile)
    return Widgets.Dropdown(anchor, MenuItems(launcher, login, profile), function(item) item.act() end,
        { width = 230, mouseX = event and event.MouseX, mouseY = event and event.MouseY, alignRight = not event })
end
