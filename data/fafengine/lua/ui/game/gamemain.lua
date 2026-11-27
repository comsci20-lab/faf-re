-- Engine hook (data/fafengine, mounted by the engine at /fafengine and registered
-- as a hook directory): appended to /lua/ui/game/gamemain.lua.
--
-- A replay gets the timeline bar. The engine's own modules lie under /fafengine/modules, a
-- path no FAF file has, so they are never taken as hooks of FAF's files. FAF's Lua may
-- carry the timeline itself (issue #327, /lua/ui/game/replay_timeline.lua); its own
-- CreateUI then makes the bar, so this doesn't.

-- Issue #477: in a replay, a pause the pause button didn't ask for (FAF's desync dialog calls
-- SessionRequestPause, so does the chat's /pause) stops only this viewer and never shows up as
-- Sync.PausedBy, the one way the button learns of a pause. The button then showed the other state
-- and each click did the opposite of what it showed. The engine calls OnUserPause for every pause
-- and resume asked on this machine, so in a replay the button follows it. A live game's button
-- follows the sim's pause as before.
local OldOnUserPause = OnUserPause
function OnUserPause(pause)
    OldOnUserPause(pause)
    if not SessionIsReplay() then
        return
    end
    local tabs = import('/lua/ui/game/tabs.lua')
    local controls = rawget(tabs, 'controls')
    if not controls or not controls.tabs or not rawget(tabs, 'OnPause') then
        return
    end
    for _, tab in controls.tabs do
        if tab.Data and tab.Data.pause then
            if tab:IsChecked() ~= (pause and true or false) then
                tabs.OnPause(pause and true or false)
            end
            return
        end
    end
end

if not DiskGetFileInfo('/lua/ui/game/replay_timeline.lua') then
    local OldCreateUI = CreateUI
    function CreateUI(isReplay)
        local result = OldCreateUI(isReplay)
        if isReplay then
            import('/fafengine/modules/lua/ui/game/replay_timeline.lua').Create()
        end
        return result
    end
end


do
-- Opt-in diagnostics only; this hook does not change simulation or networking settings.
local originalCreateUI = CreateUI
local recordingThread
function CreateUI(isReplay)
    local result = originalCreateUI(isReplay)
    if recordingThread then KillThread(recordingThread); recordingThread = nil end
    if isReplay or not SessionIsMultiplayer() or not GetPreference('microchip_network_diagnostics', false) then
        return result
    end
    recordingThread = ForkThread(function()
        local recorder = import('/fafengine/lua/diagnostics/networkrecorder.lua').New()
        local seenClients, startupWaits = false, 0
        LOG('MicrochipNetDiag START interval_seconds=2; passive local recording, not a lag diagnosis')
        while true do
            local ok, clients = pcall(GetSessionClients)
            if ok and type(clients) == 'table' and next(clients) ~= nil then
                seenClients = true
                local captured, lines = pcall(function()
                    return recorder:Capture(clients, GetSystemTimeSeconds(), GameTick())
                end)
                if not captured then WARN('MicrochipNetDiag STOP: sample could not be recorded'); break end
                for _, line in ipairs(lines) do LOG(line) end
            else
                if seenClients or startupWaits >= 30 then break end
                startupWaits = startupWaits + 1
            end
            WaitSeconds(2)
        end
        LOG('MicrochipNetDiag STOP')
    end)
    return result
end

end
