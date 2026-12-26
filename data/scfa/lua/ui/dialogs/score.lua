-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/dialogs/score.lua.
--
-- The score screen gets a scale that fits the window (uiscale.lua's BeginScore), and a touch screen's fingers are the
-- menus' on it: it covers the map, which they moved until then, after the game's end too.
do
    -- Keep FAF's session teardown and data requirements, but poll on UI frames:
    -- the simulation can stop advancing as soon as the player disconnects.
    local fafCreateDialog = CreateDialog
    local waiting
    function CreateDialog(victory, showCampaign, operationVictoryTable, midGame)
        if showCampaign or midGame or not rawget(_G, 'ScfaUi_Svg') then
            return fafCreateDialog(victory, showCampaign, operationVictoryTable, midGame)
        end
        if waiting or dialog then return end
        local started = GetSystemTimeSeconds()
        LOG('END SCREEN: score requested')
        local frame = GetFrame(0)
        local ui = import('/lua/ui/uiutil.lua')
        local stats = import('/lua/ui/dialogs/hotstats.lua')
        local text = ui.CreateText(frame, 'Waiting for final scores...', 22, ui.bodyFont, true)
        text.Depth:Set(frame:GetTopmostDepth() + 1)
        import('/lua/maui/layouthelpers.lua').AtCenterIn(text, frame)
        text:DisableHitTest()
        waiting = text
        scoreScreenActive = true
        if not import('/lua/ui/dialogs/disconnect.lua').ScfaMatchEnded then
            SessionEndGame()
        end
        DisableWorldSounds()
        StopAllSounds()
        local warned = false
        text.OnFrame = function(self)
            local data = stats.scoreData
            local elapsed = GetSystemTimeSeconds() - started
            if data and data.interval and data.current and data.history then
                self:SetNeedsFrameUpdate(false)
                self:Destroy()
                waiting = nil
                LOG(string.format('END SCREEN: scores ready in %.3fs', elapsed))
                CreateDialog2(victory, showCampaign, operationVictoryTable, midGame)
                return
            end
            if SessionIsPaused() then SessionResume() end
            if elapsed >= 10 and not warned then
                warned = true
                WARN('END SCREEN: still waiting for final score data after 10s')
                self:SetText('Still waiting for final scores. You can exit from the game menu.')
            end
        end
        text:SetNeedsFrameUpdate(true)
    end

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
