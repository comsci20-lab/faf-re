-- Pictures of maps that are not on this computer: the content server's small preview of a map by its folder name,
-- the picture FAF's own client shows for a game's map (FafLibrary_MapPreview). Every map picture of the launcher asks
-- here (Widgets.MapPicture), so a map is downloaded once per run however many tiles show it; the files stay on disk
-- for the next run. A map the content server has no preview for (a generated map, a private one) keeps the map icon.

local known = {}   -- folder (lower case) -> the picture's path, or false when there is none
local pending = {} -- folder -> true while its picture downloads or waits to be mounted
local jobs = {}    -- download id -> folder
local retryAt = {} -- folder -> when a download that failed (not for want of a preview) may be tried again
local kRetrySeconds = 60
local waiting = false -- pictures on disk that the game can't read until the folder is mounted again
local generation = 0  -- moves on when a picture came or failed: the frames waiting look again

--- The picture of map `folder`: path, nil when it can be shown; nil, true while it is on its way; nil, false when
--- there is none (or this engine can't fetch it); nil, false, true when its download failed and is tried again in a
--- minute.
function Get(folder)
    if not folder or folder == '' or not rawget(_G, 'FafLibrary_MapPreview') then
        return nil, false
    end
    local key = string.lower(folder)
    if retryAt[key] then
        if GetSystemTimeSeconds() < retryAt[key] then
            return nil, false, true -- tried again later: the frame keeps listening (no loading bar)
        end
        retryAt[key] = nil
    end
    local path = known[key]
    if path then
        return path, false
    elseif path == false then
        return nil, false
    elseif pending[key] then
        return nil, true
    end
    local found, id = FafLibrary_MapPreview(key)
    if found then
        known[key] = found
        return found, false
    end
    if id and id > 0 then
        jobs[id] = key
        pending[key] = true
        return nil, true
    elseif id == 0 then
        waiting = true -- on disk from an earlier run, not mounted yet
        pending[key] = true
        return nil, true
    end
    known[key] = false
    return nil, false
end

--- Follows the downloads (called by the waiting frames each frame; once per frame is enough). When none is left, the
--- new pictures are mounted and the generation moves on.
local lastPoll = -1
function Poll()
    local now = GetSystemTimeSeconds()
    if now == lastPoll then
        return
    end
    lastPoll = now
    local busy = false
    local ended = false
    for id, key in jobs do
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
                pending[key] = nil
                if string.find(message, 'HTTP 404', 1, true) then
                    known[key] = false -- no preview there: not asked for again in this run
                else
                    retryAt[key] = GetSystemTimeSeconds() + kRetrySeconds -- the network or the disk: later again
                end
                LOG('LAUNCHER: map preview ' .. key .. ': ' .. message)
            end
        end
    end
    for key, at in retryAt do
        if now >= at then
            retryAt[key] = nil
            ended = true -- a failed one may be tried again: the frames listening ask again
        end
    end
    if not busy and waiting then
        waiting = false
        FafLibrary_MountThumbnails()
        for key in pending do
            pending[key] = nil -- asked again: now readable
        end
        ended = true
    end
    if ended then
        generation = generation + 1
    end
end

--- Moves on each time pictures came or failed.
function Generation()
    return generation
end

--- How many previews are on their way (tests).
function Pending()
    local count = 0
    for _ in pending do
        count = count + 1
    end
    return count
end
