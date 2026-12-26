-- Read the completed match only. A missing army after defeat is a gap, never a drop to zero.
local function Field(group, key, field, multiplier)
    return function(score)
        local section = score[group] and score[group][key]
        local value = section and section[field]
        if type(value) == 'number' then
            return value * (multiplier or 1)
        end
    end
end

local function Resource(name)
    local incoming, outgoing = name .. 'in', name .. 'out'
    local reclaimed = Field('resources', incoming, 'reclaimed')
    local total = Field('resources', incoming, 'total')
    return {
        { 'Income/s', Field('resources', incoming, 'rate', 10) },
        { 'Total', total },
        { 'Spent', Field('resources', outgoing, 'total') },
        { 'Reclaimed', reclaimed },
        { 'Reclaim %', function(score)
            local amount, income = reclaimed(score), total(score)
            if amount and income and income > 0 then return amount / income * 100 end
        end },
        { 'Overflow', Field('resources', outgoing, 'excess') },
        { 'Stored', Field('resources', 'storage', name == 'mass' and 'storedMass' or 'storedEnergy') },
    }
end

local destroyed = Field('general', 'kills', 'mass')
local lost = Field('general', 'lost', 'mass')
local function Trade(score)
    local a, b = destroyed(score), lost(score)
    if a and b then return a - b end
end

local function Units(key)
    local metrics = { { 'All units', Field('general', key, 'count') } }
    for _, pair in ipairs({ { 'Land', 'land' }, { 'Air', 'air' }, { 'Navy', 'naval' },
        { 'Structures', 'structures' }, { 'Experimental', 'experimental' }, { 'ACU', 'cdr' } }) do
        table.insert(metrics, { pair[1], Field('units', pair[2], key) })
    end
    return metrics
end

Groups = {
    { 'Mass', Resource('mass') },
    { 'Energy', Resource('energy') },
    { 'Mass value', { { 'Net trade', Trade }, { 'Destroyed', destroyed }, { 'Lost', lost },
        { 'Mass built', Field('general', 'built', 'mass') },
        { 'Kill / loss', function(score)
            local a, b = destroyed(score), lost(score)
            if a and b and b > 0 then return a / b end
        end } } },
    { 'Built', Units('built') }, { 'Kills', Units('kills') }, { 'Losses', Units('lost') },
}

-- An optional work table lets the live screen copy a bounded batch per frame.
function Timeline(data, seconds, work)
    local times, points = work and work.times or {}, work and work.points or {}
    local step = data.interval or 30
    local history = data.history or {}
    local first = table.getn(times) + 1
    local last = work and first + 63 or table.getn(history)
    for i = first, last do
        local sample = history[i]
        if not sample then break end
        times[i], points[i] = data.times and data.times[i] or (i - 1) * step, sample
    end
    if work and times[last] and history[last + 1] then return nil end
    local n = table.getn(times)
    if n == 0 or seconds > times[n] then n = n + 1 end
    times[n], points[n] = math.max(times[n] or 0, seconds), data.current
    -- Observer updates arrive just after the half-minute boundaries, up to one score update apart.
    return { times = times, points = points, count = n, tolerance = data.times and 2 or 0 }
end

-- A replay's observer has its own army indices and sample times, independent of the menu's background battle.
function Replay(samples, roster)
    local data = { history = {}, times = {}, current = {} }
    local players, teams, seen = {}, {}, {}
    for _, player in ipairs(roster or {}) do
        teams[player.name] = tonumber(player.team)
    end
    for i, sample in ipairs(samples) do
        local point = {}
        for _, army in ipairs(sample.armies) do
            local id = army.index
            if not seen[id] then
                seen[id] = true
                table.insert(players, { index = id, name = army.name ~= '' and army.name or ('Army ' .. id),
                    team = teams[army.name] })
            end
            point[id] = army.score
        end
        data.times[i], data.history[i], data.current = sample.tick / 10, point, point
    end
    table.sort(players, function(a, b) return a.index < b.index end)
    data.seconds = data.times[table.getn(data.times)]
    return data, players
end

function Select(players, focus)
    local first = players[1]
    for _, p in ipairs(players) do
        if p.index == focus then first = p end
    end
    local selected = { first }
    for _, p in ipairs(players) do
        if p ~= first and (first.team == 1 or not first.team or p.team ~= first.team) then
            table.insert(selected, p)
            break
        end
    end
    return selected
end

function Series(timeline, player, metric)
    local values = {}
    for i, point in ipairs(timeline.points) do
        local score = point[player.index]
        if score then values[i] = metric[2](score) end
    end
    return values
end

-- Find the largest absolute movement in a complete window for the first player.
-- Skip gaps and partial windows, allowing for the observer's score update cadence.
function Swing(timeline, values, duration)
    local best, finish, start = -1, nil, 1
    for i, t in ipairs(timeline.times) do
        if not values[i] then
            start = i + 1
        else
            while start < i and t - timeline.times[start] > duration + timeline.tolerance do start = start + 1 end
            if math.abs(t - timeline.times[start] - duration) <= timeline.tolerance then
                local change = math.abs(values[i] - values[start])
                if change > best and change > 0 then
                    best, finish = change, i
                end
            end
        end
    end
    return finish
end

function Window(timeline, finish, duration)
    local start = finish
    while start > 1 and timeline.times[finish] - timeline.times[start - 1] <= duration + timeline.tolerance do
        start = start - 1
    end
    return start
end

function Nearest(timeline, seconds)
    for i = 2, timeline.count do
        if seconds < (timeline.times[i - 1] + timeline.times[i]) / 2 then return i - 1 end
    end
    return timeline.count
end

function Clock(t)
    return string.format('%02d:%02d', math.floor(t / 60), math.floor(t - math.floor(t / 60) * 60))
end

-- Long-form CSV, including all measures for the selected players. Neutralise spreadsheet formulas.
function Export(timeline, selected)
    local rows = { 'seconds,army,player,category,metric,value' }
    for _, p in ipairs(selected) do
        local name = string.gsub(p.name, '[%c]', ' ')
        if string.find(name, '^%s*[=+@%-]') then name = "'" .. name end
        local id = ',' .. p.index .. ',"' .. string.gsub(name, '"', '""') .. '",'
        for _, group in ipairs(Groups) do
            for _, metric in ipairs(group[2]) do
                local prefix = id .. group[1] .. ',' .. metric[1] .. ','
                local values = Series(timeline, p, metric)
                for i, t in ipairs(timeline.times) do
                    if values[i] then table.insert(rows, t .. prefix .. values[i]) end
                end
            end
        end
    end
    return table.concat(rows, '\r\n')
end
