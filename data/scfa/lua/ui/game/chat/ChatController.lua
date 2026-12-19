-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/chat/ChatController.lua.
--
-- Every chat entry keeps the game time it came in; the updated UI visuals show it in front of the sender.
do
    local fafAppendEntry = AppendEntry
    function AppendEntry(entry)
        if entry and not entry.ScfaTime then
            entry.ScfaTime = GetGameTimeSeconds()
        end
        return fafAppendEntry(entry)
    end
end
