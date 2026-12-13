-- Engine hook on /lua/simInit.lua (appended to FAF's file).
--
-- The launcher's changelog preview starts a sandbox skirmish with the game option ScfaPreview (the unit and its
-- changed values); the scene is built once the session has begun. Any other game is untouched.

do
    local beginSession = BeginSession
    function BeginSession()
        beginSession()
        local options = ScenarioInfo.Options or {}
        if type(options.ScfaPreview) == 'table' then
            ForkThread(import('/scfa/modules/lua/sim/unitpreview.lua').Run, options.ScfaPreview)
        end
    end
end

-- The single-player campaign (issue #573) on FAF's game data, which expects pieces only FAF's co-op mode supplies:
-- * FAF's /lua/cinematics.lua loops over ScenarioInfo.HumanPlayers (army name -> army index) when a cinematic ends,
--   and only co-op's simInit hook fills it. The script stopped there, so the tutorial never made its commander.
-- * FAF's /lua/scenariotriggers.lua (AreaTriggerThread) calls ScenarioUtils.GetUnitsInArea and FindUnitInArea, which
--   FAF's /lua/sim/scenarioutilities.lua no longer has (now GetUnitsInMultiRect, FindUnitInMultiRect); co-op replaces
--   that thread. Operation 1's area triggers stopped with "access to nonexistent global variable".
-- * FAF's ScenarioFramework.EndOperation finds the operation file from ScenarioInfo.Options.ScenarioFile, which FAF's
--   lobby sets and the single-player launch (/lua/singleplayerlaunch.lua) doesn't. A won or lost operation stopped with
--   a gsub error, so no result screen came and the next operation never unlocked. The scenario's own path fills it.
-- * The 2007 EndOperation told the front end which campaign, operation and difficulty ended; FAF's sends neither, so
--   nothing saved the result. ScenarioInfo.campaignInfo (from the single-player launch; the faction picked in
--   operation 1 is written there by OnFactionSelect) goes with it again, and /lua/ui/campaign/campaignmanager.lua
--   saves it.
-- All only in a single-player campaign game: not a skirmish, no HumanPlayers from co-op, one human army. Co-op,
-- skirmish and every multiplayer game stay as they were.
do
    local fillHumanPlayers = false

    local function IsSinglePlayerCampaign()
        if ScenarioInfo.type == 'skirmish' or ScenarioInfo.HumanPlayers ~= nil then
            return false
        end
        local humans = 0
        for _, army in (ScenarioInfo.ArmySetup or {}) do
            if army.Human then
                humans = humans + 1
            end
        end
        return humans == 1
    end

    local campaignSetupSession = SetupSession
    function SetupSession()
        campaignSetupSession()
        fillHumanPlayers = IsSinglePlayerCampaign()
        if fillHumanPlayers then
            ScenarioInfo.HumanPlayers = {}
            local ScenarioUtils = import('/lua/sim/scenarioutilities.lua')
            if not rawget(ScenarioUtils, 'GetUnitsInArea') and ScenarioUtils.GetUnitsInMultiRect then
                rawset(ScenarioUtils, 'GetUnitsInArea', function(rectangles, category, aiBrain, requireBuilt)
                    return ScenarioUtils.GetUnitsInMultiRect(category, rectangles, aiBrain, requireBuilt)
                end)
            end
            if not rawget(ScenarioUtils, 'FindUnitInArea') and ScenarioUtils.FindUnitInMultiRect then
                rawset(ScenarioUtils, 'FindUnitInArea', ScenarioUtils.FindUnitInMultiRect)
            end
            local options = ScenarioInfo.Options
            if options and not options.ScenarioFile then
                options.ScenarioFile = ScenarioInfo.file or
                    (ScenarioInfo.script and string.gsub(ScenarioInfo.script, '_script%.lua$', '_scenario.lua'))
            end
            local ScenarioFramework = import('/lua/ScenarioFramework.lua')
            local endOperationT = ScenarioFramework.EndOperationT
            rawset(ScenarioFramework, 'EndOperationT', function(opData)
                local info = ScenarioInfo.campaignInfo
                if opData and info then
                    opData.opKey = opData.opKey or info.opKey
                    opData.campaignID = opData.campaignID or info.campaignID or (options and options.FACampaignFaction)
                    opData.difficulty = opData.difficulty or info.difficulty
                end
                return endOperationT(opData)
            end)
            LOG('Campaign: single-player campaign game, co-op pieces filled in (scenario file ' ..
                tostring(options and options.ScenarioFile) .. ')')
        end
    end

    local campaignOnCreateArmyBrain = OnCreateArmyBrain
    function OnCreateArmyBrain(index, brain, name, nickname)
        campaignOnCreateArmyBrain(index, brain, name, nickname)
        local info = ScenarioInfo.ArmySetup[name]
        if fillHumanPlayers and info and info.Human then
            ScenarioInfo.HumanPlayers[name] = index
        end
    end
end

-- The launcher's background battle (game option ScfaMenuBattle): AI armies fight behind the launcher; the player
-- watches (/scfa/modules/lua/sim/menubattle.lua).
do
    local battleBeginSession = BeginSession
    function BeginSession()
        battleBeginSession()
        local options = ScenarioInfo.Options or {}
        if options.ScfaMenuBattle == true or options.ScfaMenuBattle == 'true' then
            ForkThread(import('/scfa/modules/lua/sim/menubattle.lua').Run, options)
        end
    end
end
