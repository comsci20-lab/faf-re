-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/recall.lua.
--
-- Remastered UI look (Options > Interface): the recall vote is a glass panel under the top menu
-- (/scfa/modules/lua/ui/game/voteglass.lua): one block a voter, the player's Yes / No while they can answer, the time
-- left, then the result for five seconds. The sim's messages and FAF's announcements are as FAF has them.
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
    local function Votes()
        return import('/scfa/modules/lua/ui/game/voteglass.lua')
    end
    local fafRequestHandler = RequestHandler
    local vote = false -- { blocks, yes, no, can, start, duration, result }
    local closing = false

    local function Draw()
        if not vote then
            return
        end
        local spec = { title = LOC('<LOC scfa_vote_0010>Recall') }
        if vote.result ~= nil then
            spec.line = vote.result and LOC('<LOC diplomacy_0023>Recalling...') or
                LOC('<LOC diplomacy_0024>Not ready for recall')
        elseif vote.blocks then
            spec.line = vote.can and LOC('<LOC scfa_vote_0011>Your team asks to leave the battle together') or
                LOC('<LOC diplomacy_0025>Waiting for teammate to respond...')
        else
            -- FAF's case without a block count: a team of two where the one who asked is out
            spec.line = vote.can and LOC('<LOC diplomacy_0026>Your teammate has requested you to recall') or
                LOC('<LOC diplomacy_0025>Waiting for teammate to respond...')
        end
        if vote.blocks then
            spec.blocks = { count = vote.blocks, yes = vote.yes, no = vote.no }
        end
        if vote.can and vote.result == nil then
            local function Answer(yes)
                SimCallback({ Func = 'SetRecallVote', Args = { From = GetFocusArmy(), Vote = yes } })
                vote.can = false
                Draw()
            end
            spec.buttons = {
                { label = LOC('<LOC diplomacy_0016>Yes'), onClick = function() Answer(true) end },
                { label = LOC('<LOC diplomacy_0017>No'), red = true, onClick = function() Answer(false) end },
            }
        end
        if vote.result == nil and vote.start then
            spec.timer = { start = vote.start, duration = vote.duration }
        end
        Votes().Show('recall', spec)
    end

    local function Finish()
        vote = false
        if closing then
            KillThread(closing)
            closing = false
        end
        Votes().Close('recall')
    end

    local function Handle(data)
        if data.CannotRequest ~= nil then
            import('/lua/ui/game/diplomacy.lua').SetCannotRequestRecallReason(data.CannotRequest)
        end
        if data.Open then
            if closing then
                KillThread(closing)
                closing = false
            end
            vote = { blocks = data.Blocks, yes = 0, no = 0, can = data.CanVote, start = data.StartTime or
                GetGameTimeSeconds(), duration = data.Open }
        end
        if vote and (data.Yes or data.No) then
            vote.yes = vote.yes + (data.Yes or 0)
            vote.no = vote.no + (data.No or 0)
        end
        if data.Close ~= nil then
            if vote then
                vote.result = data.Close and true or false
                vote.can = false
            end
            import('/lua/ui/game/announcement.lua').CreateAnnouncement(data.Close and
                LOC('<LOC diplomacy_0021>The recall vote passed.') or LOC('<LOC diplomacy_0022>The recall vote did not pass.'))
            if closing then
                KillThread(closing)
            end
            closing = ForkThread(function()
                WaitSeconds(5)
                closing = false
                Finish()
            end)
        elseif data.Cancel then
            Finish()
            return
        end
        Draw()
    end

    function RequestHandler(data)
        if not Remaster.Enabled() then
            return fafRequestHandler(data)
        end
        local ok, why = pcall(Handle, data)
        if not ok then
            WARN('recall: ' .. tostring(why))
        end
    end
end
