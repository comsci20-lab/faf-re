-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/dialogs/score.lua.
--
-- The score screen gets a scale that fits the window (uiscale.lua's BeginScore), and a touch screen's fingers are the
-- menus' on it: it covers the map, which they moved until then, after the game's end too.
do
    local fafCreateDialog2 = CreateDialog2
    function CreateDialog2(victory, showCampaign, operationVictoryTable, midGame)
        import('/scfa/modules/lua/ui/uiscale.lua').BeginScore()
        if rawget(_G, 'Touch_SetFingers') then
            Touch_SetFingers(true)
        end
        fafCreateDialog2(victory, showCampaign, operationVictoryTable, midGame)
    end
end

-- The post-game report is independent of the in-game skin. Keep FAF's screen available.
do
    local fafCreateSkirmishScreen = CreateSkirmishScreen
    function CreateSkirmishScreen(victory, showCampaign, operationVictoryTable)
        if showCampaign or not rawget(_G, 'ScfaUi_Svg') then
            return fafCreateSkirmishScreen(victory, showCampaign, operationVictoryTable)
        end
        if dialog then
            return
        end
        local hotstats = import('/lua/ui/dialogs/hotstats.lua')
        local ok, report = pcall(import, '/scfa/modules/lua/ui/game/endglass.lua')
        if not ok then
            WARN('END SCREEN: ' .. tostring(report))
            return fafCreateSkirmishScreen(victory, showCampaign, operationVictoryTable)
        end
        local opened, screen = pcall(report.Open, victory, hotstats.scoreData,
            function()
                pcall(hotstats.clean_view)
                ConExecute('ren_Oblivion false')
                if HasCommandLineArg('/gpgnet') then
                    import('/lua/ui/dialogs/eschandler.lua').SafeQuit()
                else
                    ExitGame()
                end
            end, function()
                dialog = false
                fafCreateSkirmishScreen(victory, showCampaign, operationVictoryTable)
            end)
        if not opened then
            report.Close()
            WARN('END SCREEN: the updated screen failed: ' .. tostring(screen))
        end
        if not opened or not screen then
            return fafCreateSkirmishScreen(victory, showCampaign, operationVictoryTable)
        end
        dialog = screen.root
    end
end
