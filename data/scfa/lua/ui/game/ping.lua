-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/ping.lua.
--
-- Remastered UI look (Options > Interface): a marker's name is asked in the glass input dialog
-- (/scfa/modules/lua/ui/game/inputglass.lua); the ping goes out as FAF sends it.
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
    local fafNamePing = NamePing

    function NamePing(callback, curName)
        if not Remaster.Enabled() then
            return fafNamePing(callback, curName)
        end
        if dialog then
            return
        end
        local cb = callback
        dialog = import('/scfa/modules/lua/ui/game/inputglass.lua').Open('<LOC markers_0000>Enter Marker Name', nil,
            function(markerName)
                cb(markerName)
            end)
        if dialog then
            dialog.OnClosed = function()
                dialog = nil
            end
        end
    end
end
