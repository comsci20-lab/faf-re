-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/dialogs/desync.lua, whose locals it shares.
--
-- With Remastered UI look (Options > Interface) a desync opens the design's dialog (desyncglass.lua) in place of
-- FAF's popup. A game still pauses once as FAF's does (a replay doesn't), and "Don't tell me any more" still silences
-- later ones.
local ScfaUpdateDialog = UpdateDialog
function UpdateDialog(beatNumber, strings)
    -- A replay's desync stops nothing but the playback, so neither dialog pauses it: a pause there left the replay
    -- paused (dimmed, with the pause frame) after the box was closed, which looked like part of the desync.
    if SessionIsReplay() then
        firstPause = true
    end
    local ok, remaster = pcall(import, '/scfa/modules/lua/ui/remaster/remaster.lua')
    if not (ok and remaster.Enabled() and rawget(_G, 'ScfaUi_Svg')) then
        return ScfaUpdateDialog(beatNumber, strings)
    end
    WARN("Desync at beat " .. beatNumber .. " tick " .. GetGameTimeSeconds())
    if beatNumber >= 2 and not firstPause then
        SessionRequestPause()
        firstPause = true
    end
    if doesntCare or dialog then
        return
    end
    local opened, made = pcall(import('/scfa/modules/lua/ui/game/desyncglass.lua').Open, beatNumber, strings,
        function(quiet)
            dialog = false
            doesntCare = quiet
        end)
    if opened and made then
        dialog = made
    else
        WARN('DESYNC DIALOG: the updated dialog failed: ' .. tostring(made))
        return ScfaUpdateDialog(beatNumber, strings)
    end
end
