
-- The single-player campaign (issue #573) on FAF's game data, whose briefing can't start an operation:
-- * CreateUI makes the Launch button and disables it, and nothing enables it again (FAF plays its campaign through the
--   co-op lobby). The 2007 briefing leaves it enabled, so it is enabled again here once the briefing is built.
-- * /lua/ui/campaign/selectcampaign.lua opens operation 1 after the first-time timeline movie as
--   CreateUI('X1CA_001', operationData), the old call shape; FAF's CreateUI takes (parent, scenarioPath) and stopped
--   there with a gsub error. That call is turned into the one the operation list makes, CreateUI(nil, opMap).
--   /lua/ui/campaign/campaignmanager.lua's LaunchBriefing (the next briefing after an operation) makes the same old
--   call with the campaign's faction after it; the briefing starts from the profile's last faction, so that is set to
--   it first. (The difficulty it also passes can't be preset: FAF's briefing reads 'campaign.difficulty' as a path
--   into the campaign table, while SetToCurrentProfile stores that name as one key, so the briefing starts at Normal.)
-- * CreateUI's title is the operation data's opName, which FAF's missions have. Forged Alliance's own operations call it
--   long_name, as the 2007 briefing does, and the title read "[no text]"; it is taken over here.
-- * With no parent (the campaign's own briefing, not the co-op lobby's) our engine's briefing opens instead
--   (/scfa/modules/lua/ui/launcher/briefing.lua) and its way back is the launcher's Campaign page. All of the above
--   stays for a build where it fails to open.
do
    local scfaBriefingCreateUI = CreateUI

    function CreateUI(parent, scenarioPath, campaignID)
        if type(parent) == 'string' and type(scenarioPath) == 'table' and scenarioPath.opMap then
            if type(campaignID) == 'string' then
                Prefs.SetToCurrentProfile('last_faction', campaignID)
                Prefs.SetToCurrentProfile('LastFaction', ({ uef = 1, aeon = 2, cybran = 3 })[campaignID] or 1)
            end
            parent, scenarioPath = nil, scenarioPath.opMap
        end

        if not parent then
            local opened, why = pcall(function()
                import('/scfa/modules/lua/ui/launcher/briefing.lua').Open(scenarioPath, function()
                    import('/scfa/modules/lua/ui/launcher/launcher.lua').ShowCampaign()
                end)
            end)
            if opened then
                return
            end
            WARN("BRIEFING: failed to open, FAF's briefing instead: " .. tostring(why))
        end

        local operation = import((string.gsub(scenarioPath, '_scenario.lua', '_operation.lua'))).operationData
        operation.opName = operation.opName or operation.long_name

        local createButtonStd = UIUtil.CreateButtonStd
        local launchButton = nil
        UIUtil.CreateButtonStd = function(buttonParent, filename, label, ...)
            local button = createButtonStd(buttonParent, filename, label, unpack(arg))
            if label == '<LOC opbrief_0003>Launch' then
                launchButton = button
            end
            return button
        end
        local ok, err = pcall(scfaBriefingCreateUI, parent, scenarioPath)
        UIUtil.CreateButtonStd = createButtonStd
        if not ok then
            error(err, 0)
        end

        if launchButton then
            launchButton:Enable()
        end
    end
end
