-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/diplomacy.lua, so its locals are FAF's.
--
-- Updated UI visuals (Options > Interface): diplomacy is one glass panel (/scfa/modules/lua/ui/game/diplglass.lua),
-- which reads and sets FAF's state here (sharing, allied victory, the draw offer, the recall) through FAF's own sim
-- calls, and an alliance offered to the player waits under the top menu instead of FAF's dialog.
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
    local function Panel()
        return import('/scfa/modules/lua/ui/game/diplglass.lua')
    end

    function ScfaState()
        return { share = shareResources, victory = alliedVictory, draw = drawOffered }
    end

    function ScfaSetShare(on)
        shareResources = on
        SimCallback({ Func = 'SetResourceSharing', Args = { Army = GetFocusArmy(), Value = on } })
    end

    function ScfaSetVictory(on)
        alliedVictory = on
        SimCallback({ Func = 'RequestAlliedVictory', Args = { Army = GetFocusArmy(), Value = on } })
    end

    function ScfaSetDraw(on)
        drawOffered = on
        SimCallback({ Func = 'SetOfferDraw', Args = { Army = GetFocusArmy(), Value = on } })
        SessionSendChatMessage({ to = 'all', ConsoleOutput = on and '<LOC diplomacy_0000>has offered a draw.' or
            '<LOC diplomacy_0001>has rescinded their draw offer.' })
    end

    -- FAF's recall: asks first, then votes and expects the sim to take it.
    function ScfaRecall()
        if GetCannotRequestRecallReason() then
            return
        end
        local text = '<LOC diplomacy_0027>Are you sure you want to recall from battle?'
        local focus = GetFocusArmy()
        for index, army in GetArmiesTable().armiesTable do
            if index ~= focus and not army.outOfGame and not army.civilian and IsAlly(focus, index) then
                text = "<LOC diplomacy_0019>Are you sure you're ready to recall from battle? This will send a request to your team."
                break
            end
        end
        UIUtil.QuickDialog(GetFrame(0), text, '<LOC _Yes>', function()
            SimCallback({ Func = 'SetRecallVote', Args = { From = GetFocusArmy(), Vote = true } })
            SetCannotRequestRecallReason('active')
            import('/lua/ui/game/tabs.lua').CollapseWindow()
        end, '<LOC _No>', nil, nil, nil, nil, { worldCover = false, enterButton = 1, escapeButton = 2 })
    end

    local function Refresh()
        if Remaster.Enabled() then
            local ok, why = pcall(function() Panel().Refresh() end)
            if not ok then
                WARN('diplomacy: ' .. tostring(why))
            end
        end
    end

    local fafAnnounce = Announce
    function Announce(msg)
        fafAnnounce(msg)
        Refresh()
    end

    local fafSetReason = SetCannotRequestRecallReason
    function SetCannotRequestRecallReason(reason)
        fafSetReason(reason)
        Refresh()
    end

    local fafOffer = CreateOfferDialogue
    function CreateOfferDialogue(action)
        if Remaster.Enabled() then
            local ok, entry = pcall(function()
                return Panel().Offer(action, function(word) SendAnswer(action.From, word) end)
            end)
            if ok and entry then
                return entry
            end
            WARN('diplomacy: offer falls back to FAF\'s dialog: ' .. tostring(entry))
        end
        return fafOffer(action)
    end
end
