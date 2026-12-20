-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/chat/ChatUtils.lua.
--
-- Remastered UI look: with a measuring line in the design's look (ChatLineInterface's hook), a message's words start
-- on the row under its header, and every row is as wide as the room right of the names. A message also keeps the
-- game time it first came in, which the header shows.
do
    local fafWrapEntry = WrapEntry
    function WrapEntry(entry, measureLine)
        if not entry.ScfaTime then
            entry.ScfaTime = GetGameTimeSeconds and GetGameTimeSeconds() or 0
        end
        if not (measureLine and measureLine._scfa) then
            return fafWrapEntry(entry, measureLine)
        end
        -- in this look the header's name starts where the words of the rows below it start
        local lines = MauiWrapText(entry.Text or '',
            function() return measureLine.Right() - measureLine.Name.Left() end,
            function(chunk) return measureLine.Text:GetStringAdvance(chunk) end)
        -- a player's words start on the row under the header; a notice's on the header row
        local wrapped = (entry.ArmyID and entry.ArmyID > 0) and { '' } or {}
        for _, line in lines do
            table.insert(wrapped, line)
        end
        if table.getn(wrapped) == 0 then
            wrapped = { '' }
        end
        entry.WrappedText = wrapped
    end
end
