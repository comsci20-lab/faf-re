-- What the launcher's Campaign page lists (coop.lua): FAF's missions by campaign, the game's own six operations (the
-- single-player campaign, whose briefings and results are on this computer), and the films, the tutorial and the
-- credits. Without FAF the operations stand in for its Forged Alliance missions, so the page works offline.

local T = import('/scfa/modules/lua/ui/launcher/lang.lua').T

kFactions = { 'uef', 'aeon', 'cybran' }

-- The credits of each faction, as FAF's /lua/ui/campaign/selectcampaign.lua plays them.
local kCredits = {
    uef = { film = 'Credits_UEF', cue = 'X_FMV_UEF_Credits', voice = 'SCX_UEF_Credits_VO', name = 'UEF' },
    aeon = { film = 'Credits_Aeon', cue = 'X_FMV_Aeon_Credits', voice = 'SCX_Aeon_Credits_VO', name = 'Aeon' },
    cybran = { film = 'Credits_Cybran', cue = 'X_FMV_Cybran_Credits', voice = 'SCX_Cybran_Credits_VO', name = 'Cybran' },
}

--- "x1ca_001" from an operation's or a FAF mission's map ("X1CA_001", "x1ca_coop_001.v0030"), to match the two.
function MapKey(folder)
    local key = string.gsub(string.lower(folder or ''), '%.v%d+$', '')
    return (string.gsub(key, '_coop_', '_'))
end

--- The six operations of Forged Alliance in the game's data, in order: key, name, story, map, `open[faction]` (it can be
--- played from its briefing) and `won` (the hardest difficulty it was won at, or nil).
function Operations()
    local Manager = import('/lua/ui/campaign/campaignmanager.lua')
    local saved = import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
    local list = {}
    for i, key in Manager.GetCampaignSequence('uef') do
        local ok, data = pcall(import, '/maps/' .. key .. '/' .. key .. '_operation.lua')
        if ok and data and data.operationData then
            -- "Operation: Dawn" is called Dawn in the list, as FAF calls its missions
            local name = string.gsub(LOC(data.operationData.long_name) or key, '^[^:]+:%s*', '')
            local operation = { key = key, number = i, name = name,
                story = LOC(data.opDesc) or '', map = data.operationData.opMap, open = {} }
            for _, faction in kFactions do
                operation.open[faction] = i == 1 or Manager.IsOperationSelectable(faction, key) and true or false
                local results = saved and saved[faction] and saved[faction][key] or {}
                for difficulty, result in results do
                    if type(result) == 'table' and result.allPrimary == true then
                        operation.won = math.max(operation.won or 0, tonumber(difficulty) or 1)
                        operation.wonAs = operation.wonAs or {}
                        operation.wonAs[faction] = true
                    end
                end
            end
            table.insert(list, operation)
        end
    end
    return list
end

--- The saved missions, the tutorial and the films; the last ones open once the campaign's last operation is won.
function Films(operations)
    local last = operations[table.getn(operations)]
    local wonAs = last and last.wonAs
    local list = {
        { key = 'load', kind = 'load', name = T('Load a saved mission'),
            story = T('Goes on with a mission you saved during the battle.') },
        { key = 'tutorial', kind = 'tutorial', name = LOC('<LOC sel_campaign_0000>Tutorial'),
            story = LOC('<LOC sel_campaign_0019>UEF Brigadier General Fletcher teaches you how to play Supreme Commander: Forged Alliance.') },
        { key = 'intro', kind = 'film', film = 'FMV_SCX_Intro', cue = 'X_FMV_Intro', voice = 'SCX_INTRO_VO',
            name = LOC('<LOC sel_campaign_0002>Introduction Movie'),
            story = LOC('<LOC sel_campaign_0020>Chronicles the events leading up to the Forged Alliance campaign.') },
        { key = 'timeline', kind = 'film', film = 'timeline', name = LOC('<LOC sel_campaign_0004>Timeline Movie'),
            story = LOC('<LOC sel_campaign_0021>Detailed breakdown of the time between the end of the Infinite War and the start of Forged Alliance.') },
        { key = 'outro', kind = 'film', film = 'FMV_SCX_Outro', cue = 'X_FMV_Outro', voice = 'SCX_Outro_VO',
            locked = not wonAs, name = LOC('<LOC sel_campaign_0006>Conclusion Movie'),
            story = LOC('<LOC sel_campaign_0022>The ending of Forged Alliance.') },
    }
    for _, faction in kFactions do
        local credits = kCredits[faction]
        table.insert(list, { key = 'credits_' .. faction, kind = 'film', film = credits.film, cue = credits.cue,
            voice = credits.voice, locked = not (wonAs and wonAs[faction]),
            name = LOC('<LOC sel_campaign_0008>Credits') .. ' - ' .. credits.name,
            story = LOC('<LOC sel_campaign_0023>All of the fine folks that made Forged Alliance a reality.') })
    end
    table.insert(list, { key = 'postoutro', kind = 'film', film = 'FMV_SCX_Post_Outro', cue = 'X_FMV_Post_Outro',
        voice = 'SCX_Post_Outro_VO', locked = not wonAs, name = LOC('<LOC sel_campaign_0010>Post-Credits Movie'),
        story = LOC('<LOC sel_campaign_0024>The End?') })
    return list
end

--- Whether any side can play an operation of the game: the first one always, a later one once the side won the one before.
function IsOpen(operation)
    for _, faction in kFactions do
        if operation.open[faction] then
            return true
        end
    end
    return false
end

local kHome = 'Forged Alliance campaign' -- what FAF calls the campaign of the game's own operations

--- The campaigns with what is in each, in order: { key, name, items }. FAF's `missions` (nil: not read) keep their
--- order and take the operation of the same map; an operation FAF has no mission of joins the game's own campaign.
function Groups(missions, operations, films)
    local groups, byName, taken = {}, {}, {}
    local own = {}
    for _, operation in operations do
        own[MapKey(operation.key)] = operation
    end
    local home = nil -- the campaign the operations belong to
    for _, mission in missions or {} do
        local name = mission.campaign ~= '' and mission.campaign or T('Co-op')
        local group = byName[name]
        if not group then
            group = { key = name, name = name, items = {} }
            byName[name] = group
            table.insert(groups, group)
        end
        table.insert(group.items, mission)
        mission.kind = 'mission'
        mission.number = table.getn(group.items)
        mission.group = group
        mission.operation = own[MapKey(mission.folder)]
        if mission.operation then
            taken[mission.operation.key] = true
            home = home or group
        end
    end
    local left = {}
    for _, operation in operations do
        if not taken[operation.key] then
            table.insert(left, operation)
        end
    end
    if left[1] then
        if not home then
            home = { key = kHome, name = kHome, items = {} }
            table.insert(groups, 1, home)
        end
        for _, operation in left do
            table.insert(home.items, { key = operation.key, kind = 'mission', name = operation.name, story = operation.story,
                campaign = home.name, faction = '', folder = '', number = operation.number, group = home,
                operation = operation, locked = not IsOpen(operation) })
        end
        table.sort(home.items, function(a, b) return a.number < b.number end)
    end
    if films and films[1] then
        local group = { key = 'films', name = T('Saves, films and tutorial'), items = films, films = true }
        for _, film in films do
            film.group = group
        end
        table.insert(groups, group)
    end
    return groups
end

--- Whether the player has won it: alone (the game's own record) or by a result FAF has of them (`own[id]`).
function Won(item, own)
    return (item.operation and item.operation.won or item.id and own and own[item.id]) and true or false
end

--- The rows on screen: each group's heading and, when it is open (or a search runs), what is in it.
function Rows(groups, open, query, own)
    local rows = {}
    query = string.lower(query or '')
    for _, group in groups do
        local found, won = {}, 0
        for _, item in group.items do
            if Won(item, own) then
                won = won + 1
            end
            if query == '' or string.find(string.lower(item.name .. ' ' .. group.name), query, 1, true) then
                table.insert(found, item)
            end
        end
        if query == '' or found[1] then
            local shown = query ~= '' or open[group.key]
            table.insert(rows, { key = 'group ' .. group.key, kind = 'group', group = group, open = shown, won = won,
                count = table.getn(group.items) })
            if shown then
                for _, item in found do
                    table.insert(rows, item)
                end
            end
        end
    end
    return rows
end

--- The player's best times by mission id from their results on FAF ({ mission, seconds, count }): alone and with others.
function Best(results)
    local best = {}
    for _, result in results do
        local entry = best[result.mission] or {}
        local with = result.count > 1 and 'others' or 'alone'
        if not entry[with] or result.seconds < entry[with] then
            entry[with] = result.seconds
        end
        best[result.mission] = entry
    end
    return best
end
