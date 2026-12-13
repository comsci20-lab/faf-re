
-- The single-player campaign (issue #573) on FAF's game data. FAF's OperationVictory only shows the result; the 2007 one
-- also saved it in the profile's campaign table, and that table is what unlocks the next operation
-- (IsOperationSelectable, GetLastCompletedOperation). It is saved again when the result names its campaign, operation
-- and difficulty, which the simInit hook adds in a single-player campaign game. Unlike 2007, a later failure doesn't
-- take back primary or secondary objectives an earlier run completed.
--
-- The 2007 one also set the front end's NextOpBriefing, which /lua/ui/uimain.lua's StartFrontEndUI (still in FAF)
-- opens instead of the main menu when the game is over. It is set again: a win that unlocks the next operation opens
-- that operation's briefing, any other result opens the same operation's briefing to try it again, and the last
-- operation opens none. Unlike 2007 (which always named the next operation and never cleared it), LaunchBriefing clears
-- it, so the briefing opens once and not again after some later game.
do
    local scfaOperationVictory = OperationVictory

    local function NextBriefing(campaign, opKey, difficulty)
        local nextOp = GetNextOperation(campaign, opKey, difficulty)
        if nextOp and IsOperationSelectable(campaign, nextOp.opID) then
            return nextOp
        end
        local saved = GetCampaignTable()[campaign]
        local thisTable = saved and saved[opKey] and saved[opKey][difficulty]
        if thisTable and thisTable.allPrimary == true and not nextOp then
            return nil -- the campaign's last operation is won
        end
        return { opID = opKey, campaignID = campaign, difficulty = difficulty }
    end

    function OperationVictory(ovTable, skipDialog)
        local campaign = ovTable and ovTable.campaignID
        local opKey = ovTable and ovTable.opKey
        local difficulty = ovTable and tonumber(ovTable.difficulty)
        if campaign and opKey and difficulty and campaignSequence[campaign] then
            local campaignTable = GetCampaignTable()
            campaignTable[campaign] = campaignTable[campaign] or {}
            campaignTable[campaign][opKey] = campaignTable[campaign][opKey] or { {}, {}, {} }
            local result = campaignTable[campaign][opKey][difficulty] or {}
            result.allPrimary = result.allPrimary == true or ovTable.allPrimary == true
            result.allSecondary = result.allSecondary == true or ovTable.allSecondary == true
            campaignTable[campaign][opKey][difficulty] = result
            SetCampaignTable(campaignTable)
            local nextBriefing = nil
            if not skipDialog then
                nextBriefing = NextBriefing(campaign, opKey, difficulty)
                SetFrontEndData('NextOpBriefing', nextBriefing)
            end
            LOG('Campaign: ' .. campaign .. ' ' .. opKey .. ' difficulty ' .. difficulty .. ' saved, all primary ' ..
                tostring(result.allPrimary) .. ', next briefing ' .. tostring(nextBriefing and nextBriefing.opID))
        end
        return scfaOperationVictory(ovTable, skipDialog)
    end

    local scfaLaunchBriefing = LaunchBriefing

    -- StartFrontEndUI opens nothing else when the briefing doesn't open: the main menu then, not an empty screen.
    function LaunchBriefing(nextOpData)
        SetFrontEndData('NextOpBriefing', nil)
        local ok, opened = pcall(scfaLaunchBriefing, nextOpData)
        if not (ok and opened) then
            WARN('Campaign: the briefing of ' .. tostring(nextOpData and nextOpData.opID) .. ' did not open: ' ..
                tostring(opened))
            import('/lua/ui/menus/main.lua').CreateUI()
            return false
        end
        return true
    end
end
