-- Changes the featured mod while the game runs: co-op's missions and FAF's usual game each have files of their own (FAF's
-- init_<mod>.lua), and co-op's hook scripts that the other has too. The window and FAF's sign-in stay; only the menus are
-- built anew. Any other featured mod, and a change that is refused, starts the game again (Launcher:RestartOn).

local kAction = 'scfa_switched_mod' -- the front end's data: what the launcher goes on with on the new files

-- The mods whose files hook nothing that the menus' Lua state runs only once, as it is made (userInit.lua, globalInit.lua).
local kInPlace = { faf = true, coop = true }

--- What the menus have loaded was read from the old files, and it lives until the game ends: every module goes, and with
--- it whatever kept another in a local, and the remembered answers of DiskGetFileInfo (userInit.lua). FAF's texts are
--- read anew as well, as co-op has its own.
local function ForgetMenus()
    local modules = rawget(_G, '__modules') or {}
    local names = {}
    for name in modules do
        table.insert(names, name)
    end
    for _, name in names do
        modules[name] = nil
    end
    if rawget(_G, 'DiskForgetFileInfo') then
        DiskForgetFileInfo()
    end
    doscript('/lua/system/Localization.lua')
    return table.getn(names)
end

--- The featured mod for a map of the player's own: the one the game runs on, but FAF's usual one on the files of its
--- co-op missions or tutorials, where such a map has no start positions. '' when it runs on none of FAF's files.
function ModForMaps(status)
    local mod = status and status.loadedMod or ''
    return (mod == 'coop' or mod == 'tutorials') and 'faf' or mod
end

--- Whether the game can go from the files it runs on to those of `mod` without a new start.
function Possible(mod)
    local status = rawget(_G, 'FafOnline_Status') and FafOnline_Status() or {}
    return rawget(_G, 'FafOnline_SwitchTo') ~= nil and kInPlace[mod] == true and kInPlace[status.loadedMod] == true
end

--- Mounts the files of `mod` and builds the menus anew, which go on with `action`; `leave` ends the launcher there is.
--- False and why when nothing changed.
function Switch(mod, action, leave)
    local ok, why = FafOnline_SwitchTo(mod)
    if not ok then
        return false, why
    end
    SetFrontEndData(kAction, action)
    -- In the next frame: the dialog or page that asked still goes on and repaints its controls.
    ForkThread(function()
        leave()
        local count = ForgetMenus()
        LOG('LAUNCHER: now on the files of ' .. mod .. ', ' .. count .. ' modules of the menus load anew')
        EngineStartFrontEndUI()
    end)
    return true
end

--- What the launcher was doing before the change of files, once.
function TakeAction()
    local action = GetFrontEndData(kAction)
    if action then
        SetFrontEndData(kAction, nil)
    end
    return action
end
