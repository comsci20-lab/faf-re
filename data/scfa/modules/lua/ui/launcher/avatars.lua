-- The pictures FAF's administration gives players (their "avatars": wide 40x20 images on FAF's content server, named
-- in the lobby's record of a player), shown beside a player's name wherever the launcher writes one
-- (Widgets.PlayerTag). A picture is downloaded once however many names show it and stays on disk for the next run
-- (FafLibrary_Thumbnail); while it is on its way the name stands without it, and the tags that wait are told when it
-- came. One hidden control follows the downloads, and only while there are any.

local Group = import('/lua/maui/group.lua').Group

local known = {}   -- address -> the picture's path, or false when there is none to show
local pending = {} -- address -> true while its picture downloads or waits to be mounted
local jobs = {}    -- download id -> address
local retryAt = {} -- address -> when a download that failed for the network's sake may be tried again
local kRetrySeconds = 60
local waiting = false -- pictures on disk that the game can't read until the folder is mounted again
local waiters = setmetatable({}, { __mode = 'k' }) -- tags to tell when a picture came
local driver = false

--- The units a picture takes beside a name: FAF's are 40 by 20 pixels.
Width, Height = 40, 20

local function Tell()
    -- the list first: a tag told may wait again at once, and a table must not grow while it is walked
    local told = {}
    for tag in waiters do
        table.insert(told, tag)
    end
    for _, tag in told do
        waiters[tag] = nil
        if not IsDestroyed(tag) and tag.AvatarCame then
            local ok, why = pcall(tag.AvatarCame, tag)
            if not ok then
                WARN('LAUNCHER: a player picture was not placed: ' .. tostring(why))
            end
        end
    end
end

local function Poll()
    local busy, ended = false, false
    local now = GetSystemTimeSeconds()
    for id, url in jobs do
        local job = FafLibrary_Job(id)
        if job and job.state == 'working' then
            busy = true
        else
            jobs[id] = nil
            ended = true
            if job and job.state == 'done' then
                waiting = true
            else
                local message = tostring(job and job.message or 'no answer')
                pending[url] = nil
                if string.find(message, 'HTTP 404', 1, true) then
                    known[url] = false -- no such picture: not asked for again in this run
                else
                    retryAt[url] = now + kRetrySeconds
                end
                LOG('LAUNCHER: player picture ' .. url .. ': ' .. message)
            end
        end
    end
    for url, at in retryAt do
        if now >= at then
            retryAt[url] = nil -- the tags that wait ask again
            ended = true
        end
    end
    if not busy and waiting then
        waiting = false
        local mounted = FafLibrary_MountThumbnails()
        for url in pending do
            pending[url] = nil -- asked again: now readable
            if not mounted then
                retryAt[url] = now + kRetrySeconds -- the folder can't be read now: not asked every frame
            end
        end
        ended = mounted and true or ended
    end
    if ended then
        Tell()
    end
    return busy or waiting or next(pending) ~= nil or next(retryAt) ~= nil
end

local function Wake()
    if not driver or IsDestroyed(driver) then
        driver = Group(GetFrame(0), 'launcher player pictures')
        driver:DisableHitTest()
        driver.Left:Set(0)
        driver.Top:Set(0)
        driver.Width:Set(1)
        driver.Height:Set(1)
        driver.OnFrame = function(self, delta)
            if not Poll() then
                self:SetNeedsFrameUpdate(false)
            end
        end
    end
    driver:SetNeedsFrameUpdate(true)
end

--- The address and the tip of the picture FAF gave player `login`, or nil.
function Of(login)
    if not login or login == '' or not rawget(_G, 'FafOnline_Avatar') then
        return nil
    end
    return FafOnline_Avatar(login)
end

--- The path of the picture at `url` when it can be shown now, else nil; `tag` (optional) then has its
--- :AvatarCame() called once the picture is there.
function Get(url, tag)
    if not url or url == '' or not rawget(_G, 'FafLibrary_Thumbnail') then
        return nil
    end
    local path = known[url]
    if path then
        return path
    elseif path == false then
        return nil
    end
    if retryAt[url] then
        if GetSystemTimeSeconds() < retryAt[url] then
            if tag then
                waiters[tag] = true -- told when it is time to ask again
            end
            Wake()
            return nil
        end
        retryAt[url] = nil
    end
    if not pending[url] then
        local found, id = FafLibrary_Thumbnail(url)
        if found then
            known[url] = found
            return found
        end
        if id and id > 0 then
            jobs[id] = url
        elseif id == 0 then
            waiting = true -- on disk from an earlier run, not mounted yet
        else
            known[url] = false -- an address the engine won't fetch: not on the chosen server's content server
            LOG('LAUNCHER: player picture ' .. url .. ': not on the content server, left out')
            return nil
        end
        pending[url] = true
        Wake()
    end
    if tag then
        waiters[tag] = true
    end
    return nil
end
