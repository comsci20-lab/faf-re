-- Restoring a multiplayer save in a lobby (issue #576; open seats #580). The host picks a save; the lobby then takes
-- the save's map and options, puts every saved player back in their slot, puts the saved AIs back, and tells every
-- player which save it is. Each player's game looks for its own copy (ScfaSave_Find) and chooses it for the launch
-- (ScfaSave_Arm); the engine then starts the game from the save instead of a new one and checks that every player sits
-- in their saved seat (SESSIONSAVE_PrepareRestore). FAF's lobby, its messages and its launch stay as they are: the
-- messages here are two more types in FAF's own lobby data ('ScfaRestore', 'ScfaRestoreHave').
--
-- `L` is what the lobby hook hands in: FAF's lobby state and functions, which are locals of FAF's lobby.lua.

local state = false -- host: { path, id, launch, slots = { [slot] = saved army }, have = { [ownerId] = bool } }
local joined = false -- joiner: the id the host restores, and whether this game has it

local function Has(name)
    local kind = type(rawget(_G, name))
    return kind == 'function' or kind == 'cfunction'
end

-- A lobby on a game server (issue #577): the server runs the only sim, so the server restores the save, not the
-- players' games. The host's lobby names the save in the game options (ScfaRestoreSave); the server reads it from the
-- host's save folder (it runs beside the host's game), so nobody else needs a copy.
local function ServerGame()
    return rawget(_G, 'ServerLobbySession') == true
end

function Available()
    return Has('ScfaSave_List') and Has('ScfaSave_Arm')
end

function Active()
    return state and true or false
end

--- The save the host restores, as shown in the lobby.
function Describe()
    if not state then
        return nil
    end
    local launch = state.launch
    return string.format('Restoring a saved game: %s, %d:%02d game time', launch.map or '?',
        math.floor((launch.gameSeconds or 0) / 60), math.mod(math.floor(launch.gameSeconds or 0), 60))
end

-- The saved army in each slot: StartSpot is the lobby slot the army had. Armies that never had a lobby slot are left
-- out: civilians, and a campaign's scripted armies (not human, no AI personality), which FAF's co-op lobby makes again
-- at every launch from the scenario (issue #578).
local function SlotsOf(launch)
    local slots = {}
    for army, options in launch.armies or {} do
        local scripted = not options.Human and (options.AIPersonality or '') == ''
        if not options.Civilian and not scripted then
            local slot = tonumber(options.StartSpot) or army
            slots[slot] = options
        end
    end
    return slots
end

-- Players of the save who were connected when it was saved keep their seat; the others' seats are open (#580).
local function SeatOpen(launch, options)
    for _, player in launch.players or {} do
        if player.name == options.PlayerName then
            return not player.connected
        end
    end
    return false
end

local function Message(L)
    local slots = {}
    for slot, options in state.slots do
        slots[slot] = {
            Name = options.PlayerName,
            OwnerID = options.OwnerID,
            Human = options.Human and true or false,
            Open = SeatOpen(state.launch, options),
        }
    end
    return { Type = 'ScfaRestore', Id = state.id, Map = state.launch.map, Slots = slots, Server = ServerGame() }
end

--- Replacements for the engine: saved player name -> the name now in that seat, for open seats someone else took.
local function Replacements(L, slots)
    local out = {}
    local gameInfo = L.GameInfo()
    for slot, saved in slots do
        local now = gameInfo.PlayerOptions[slot]
        if saved.Human and now and now.Human and now.PlayerName ~= saved.Name and saved.Open then
            out[saved.Name] = now.PlayerName
        end
    end
    return out
end

-- Host: map, options, AIs, each saved player's slot and faction, colour and team. Players who joined but aren't
-- in the save stay where they are; Check refuses the launch while one sits in a saved player's seat.
local function Apply(L)
    if not state then
        return
    end
    local gameInfo = L.GameInfo()
    for slot, options in state.slots do
        local now = gameInfo.PlayerOptions[slot]
        if options.Human then
            -- The saved player is in another slot: move them back.
            local at = L.FindSlotForID(options.OwnerID)
            if at and at ~= slot then
                if now then
                    L.HostUtils().SwapPlayers(at, slot)
                else
                    L.HostUtils().MovePlayerToEmptySlot(at, slot)
                end
                now = gameInfo.PlayerOptions[slot]
            end
        elseif not now then
            L.HostUtils().AddAI(options.PlayerName, options.AIPersonality, slot)
            now = gameInfo.PlayerOptions[slot]
        end
        if now then
            local changes = {}
            for _, key in { 'Faction', 'PlayerColor', 'ArmyColor', 'Team', 'StartSpot' } do
                if options[key] ~= nil and now[key] ~= options[key] then
                    changes[key] = options[key]
                end
            end
            if next(changes) then
                L.SetPlayerOptions(slot, changes)
            end
        end
    end
end

--- Host: starts restoring `path`. False and why when the save can't be used here.
function Start(L, path)
    local launch, why = ScfaSave_Launch(path)
    if not launch then
        return false, why
    end
    if not launch.sameBuild then
        return false, 'The save was made by another version of the game (' .. tostring(launch.build) .. ').'
    end
    local options = {}
    for key, value in (launch.scenario and launch.scenario.Options) or {} do
        options[key] = value
    end
    if not options.ScenarioFile and launch.scenario then
        options.ScenarioFile = launch.scenario.file
    end
    if ServerGame() then
        options.ScfaRestoreSave = launch.id
    end
    state = { path = path, id = launch.id, launch = launch, slots = SlotsOf(launch), have = {} }
    L.SetGameOptions(options)
    Apply(L)
    if not ServerGame() then
        local ok, armWhy = ScfaSave_Arm(path, Replacements(L, Message(L).Slots))
        if not ok then
            state = false
            return false, armWhy
        end
    end
    L.Comm():BroadcastData(Message(L))
    L.AddChatText(Describe())
    LOG('SAVE LOBBY: restoring ' .. launch.id .. ' from ' .. path)
    return true
end

--- Host: back to a new game.
function Stop(L)
    if not state then
        return
    end
    state = false
    ScfaSave_Disarm()
    if ServerGame() then
        L.SetGameOptions({ ScfaRestoreSave = false })
    end
    L.Comm():BroadcastData({ Type = 'ScfaRestore', Id = false })
    L.AddChatText('Back to a new game.')
end

--- Host: someone joined or the slots changed: put the save's layout back and tell the newcomer.
function Refresh(L)
    if not state then
        return
    end
    Apply(L)
    L.Comm():BroadcastData(Message(L))
end

--- Host, before the launch: nil when the lobby matches the save, else what's wrong.
function Check(L)
    if not state then
        return nil
    end
    local gameInfo = L.GameInfo()
    local message = Message(L)
    for slot, saved in message.Slots do
        local now = gameInfo.PlayerOptions[slot]
        if saved.Human then
            if not now or not now.Human then
                return saved.Name .. "'s seat is empty."
            end
            if now.OwnerID ~= saved.OwnerID and not saved.Open then
                return now.PlayerName .. ' sits in ' .. saved.Name .. "'s seat; only " .. saved.Name .. ' can have it.'
            end
            if not ServerGame() and now.OwnerID ~= L.LocalPlayerID() and not state.have[now.OwnerID] then
                return now.PlayerName .. " hasn't got the save yet."
            end
        end
    end
    for slot, now in gameInfo.PlayerOptions:pairs() do
        if now.Human and not message.Slots[slot] then
            return now.PlayerName .. ' sits in a seat the save has no army for.'
        end
    end
    -- The saved game goes on with the options it was started with.
    local saved = (state.launch.scenario and state.launch.scenario.Options) or {}
    for key, value in saved do
        local now = gameInfo.GameOptions[key]
        if now ~= nil and type(value) ~= 'table' and type(now) ~= 'table' and tostring(now) ~= tostring(value) then
            return 'The option ' .. tostring(key) .. ' is ' .. tostring(now) .. ', but the save was played with ' ..
                tostring(value) .. '.'
        end
    end
    -- The host's own choice, with the seats as they are now (on a game server, the server restores it).
    if ServerGame() then
        return nil
    end
    local ok, why = ScfaSave_Arm(state.path, Replacements(L, message.Slots))
    if not ok then
        return why
    end
    return nil
end

-- Joiner without the save: gets the host's copy over the lobby link (ScfaSave_Fetch), then takes it as its own.
local fetching = false -- the id being fetched

local function Fetch(L, data)
    if fetching == data.Id or not Has('ScfaSave_Fetch') then
        return fetching == data.Id
    end
    local ok, why = ScfaSave_Fetch(tostring(L.HostID()), data.Id)
    if not ok then
        L.AddChatText('The save could not be fetched from the host: ' .. tostring(why))
        return false
    end
    fetching = data.Id
    L.AddChatText('Getting the saved game from the host...')
    ForkThread(function()
        local shown = 0
        while fetching == data.Id do
            WaitSeconds(0.25)
            local fetch = ScfaSave_FetchState()
            if fetch.id ~= data.Id then
                fetching = false
                return
            end
            if fetch.phase == 'fetching' and fetch.total > 0 then
                local quarter = math.floor(4 * fetch.received / fetch.total)
                if quarter > shown and quarter < 4 then
                    shown = quarter
                    L.AddChatText(string.format('Saved game: %d%% of %.1f MB', 25 * quarter, fetch.total / 1048576))
                end
            elseif fetch.phase == 'done' then
                fetching = false
                local slots = (joined and joined.slots) or {}
                local armed, why = ScfaSave_Arm(fetch.path, Replacements(L, slots))
                L.AddChatText(armed and 'Got the saved game from the host.' or
                    ('Got the saved game from the host, but ' .. tostring(why) .. '.'))
                joined = { id = data.Id, ok = armed, slots = slots }
                L.Comm():SendData(L.HostID(), { Type = 'ScfaRestoreHave', Id = data.Id, Have = armed and true or false })
                return
            elseif fetch.phase == 'failed' or fetch.phase == 'idle' then
                fetching = false
                L.AddChatText('The saved game could not be fetched from the host: ' .. tostring(fetch.text))
                return
            end
        end
    end)
    return true
end

--- Installs the two message types in FAF's lobby (its MessageHandlers table).
function Install(L, handlers)
    handlers.ScfaRestore = {
        Accept = function(data) return data.SenderID == L.HostID() end,
        Handle = function(data)
            if not data.Id then
                joined = false
                fetching = false
                ScfaSave_Disarm()
                return
            end
            if data.Server then
                -- The game server restores it; this game only plays on (issue #577).
                if not joined or joined.id ~= data.Id then
                    L.AddChatText('Restoring a saved game on ' .. tostring(data.Map) .. '.')
                end
                joined = { id = data.Id, ok = true, slots = data.Slots or {} }
                L.Comm():SendData(L.HostID(), { Type = 'ScfaRestoreHave', Id = data.Id, Have = true })
                return
            end
            local path = ScfaSave_Find(data.Id)
            local ok, why = false, "you haven't got this save"
            if path then
                ok, why = ScfaSave_Arm(path, Replacements(L, data.Slots or {}))
            elseif Fetch(L, data) then
                why = 'it is still on its way'
            end
            if not joined or joined.id ~= data.Id or joined.ok ~= ok then
                if ok then
                    L.AddChatText('Restoring a saved game on ' .. tostring(data.Map) .. '.')
                elseif not fetching then
                    L.AddChatText('The host restores a saved game, but ' .. tostring(why) .. '.')
                end
            end
            joined = { id = data.Id, ok = ok, slots = data.Slots or {} }
            L.Comm():SendData(L.HostID(), { Type = 'ScfaRestoreHave', Id = data.Id, Have = ok and true or false })
        end,
    }
    handlers.ScfaRestoreHave = {
        Accept = function(data) return L.IsHost() end,
        Handle = function(data)
            if state and data.Id == state.id then
                local before = state.have[data.SenderID]
                state.have[data.SenderID] = data.Have and true or false
                if before ~= state.have[data.SenderID] and not data.Have then
                    L.AddChatText(tostring(data.SenderName) .. " hasn't got this save.")
                end
            end
        end,
    }
    -- A lobby starts as a new game, whatever an earlier lobby chose.
    if Has('ScfaSave_Disarm') then
        ScfaSave_Disarm()
    end
end
