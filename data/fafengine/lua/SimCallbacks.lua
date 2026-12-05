-- Engine hook on /lua/SimCallbacks.lua (appended to FAF's file).
--
-- The changelog preview's Restart: the scene built again, only in a preview session. The launcher's background battle's
-- showcase: a unit the Units page asked to see in 3D (menubattle.lua), only in that battle.

Callbacks.FafrePreviewRestart = function(data, units)
    local options = ScenarioInfo.Options or {}
    if type(options.FafrePreview) == 'table' then
        import('/fafengine/modules/lua/sim/unitpreview.lua').Restart()
    end
end

Callbacks.FafreBattleShowcase = function(data, units)
    local options = ScenarioInfo.Options or {}
    if options.FafreMenuBattle == true or options.FafreMenuBattle == 'true' then
        import('/fafengine/modules/lua/sim/menubattle.lua').Showcase(data)
    end
end
