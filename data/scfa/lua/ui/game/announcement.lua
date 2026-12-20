-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/announcement.lua, so its locals are FAF's.
--
-- Remastered UI look (Options > Interface): an announcement is a glass bar under the top menu
-- (/scfa/modules/lua/ui/game/noticeglass.lua) instead of FAF's box that grows out of the screen's top or a player's
-- line. It is skipped and replaced as FAF's are, stays as long, and calls the caller back at its end.
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
    local function Notices()
        return import('/scfa/modules/lua/ui/game/noticeglass.lua')
    end
    local fafTitle = CreateTitleAnnouncement
    local fafTitleText = CreateTitleTextAnnouncement
    local fafContract = Contract
    local fafExpand = Expand

    -- FAF's times: the background grows and shrinks around the words for about 1.5 s
    local function Show(title, body, hold, onComplete)
        if ShouldSkipAnnouncement() then
            return
        end
        AbortExistingAnnouncements()
        Notices().Notice(LOC(title), body and LOC(body) or nil, hold + 1.5, onComplete)
        if ShouldImmediatelyHideAnnouncement() then
            Notices().SetHidden(true)
        end
    end

    CreateTitleAnnouncement = function(titleText, goalControl, onCompleteCallback)
        if not Remaster.Enabled() then
            return fafTitle(titleText, goalControl, onCompleteCallback)
        end
        Show(titleText, nil, 1.4, onCompleteCallback)
    end

    CreateTitleTextAnnouncement = function(titleText, bodyText, goalControl, onCompleteCallback)
        if not Remaster.Enabled() then
            return fafTitleText(titleText, bodyText, goalControl, onCompleteCallback)
        end
        Show(titleText, tostring(bodyText), 2.2, onCompleteCallback)
    end

    function Contract()
        fafContract()
        Notices().SetHidden(true)
    end

    function Expand()
        fafExpand()
        Notices().SetHidden(false)
    end
end
