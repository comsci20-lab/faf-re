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
