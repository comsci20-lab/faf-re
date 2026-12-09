-- Engine hook on /lua/userInit.lua (appended to FAF's file).
--
-- FAF's userInit.lua wraps DiskGetFileInfo with a cache that keeps every answer for the session, "no such file"
-- included. The launcher mounts maps and mods while the game runs (and takes them out again), so a map downloaded
-- after its scenario file was looked up stayed missing until a restart. This keeps the same cache, emptied by
-- DiskForgetFileInfo(), which the engine calls after each mount change; ScfaDisk_FileInfo is the engine's own lookup.

do
    local raw = rawget(_G, 'ScfaDisk_FileInfo')
    if raw then
        local cache = {}

        ---@param file FileName
        ---@return FileInfo | false
        function DiskGetFileInfo(file)
            if type(file) ~= 'string' then error('string expected but got ' .. type(file), 2) end
            local info = cache[file]
            if info == nil then
                info = raw(file) or false
                cache[file] = info
            end
            return info
        end

        function DiskForgetFileInfo()
            cache = {}
        end
    end
end

-- The engine's own preferences were saved as fafre_<name> before 2026-12-08 and are scfa_<name> now: the options and
-- every profile move theirs once, so a player keeps what they set.
do
    local function MoveKeys(t)
        if type(t) ~= 'table' then return false end
        local old = {}
        for k, v in t do
            if type(k) == 'string' and string.sub(k, 1, 6) == 'fafre_' then
                table.insert(old, k)
            end
        end
        for _, k in old do
            local new = 'scfa_' .. string.sub(k, 7)
            if t[new] == nil then t[new] = t[k] end
            t[k] = nil
        end
        return table.getn(old) > 0
    end
    local options = GetPreference('options')
    if MoveKeys(options) then
        SetPreference('options', options)
    end
    local profile = GetPreference('profile')
    if type(profile) == 'table' and type(profile.profiles) == 'table' then
        local moved = false
        for _, one in profile.profiles do
            moved = MoveKeys(one) or moved
        end
        if moved then
            SetPreference('profile', profile)
        end
    end
end
