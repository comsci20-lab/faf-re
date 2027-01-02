-- Engine hook (data/scfa, appended to FAF's /lua/ui/game/borders.lua): each layout sets the depth of the panels at the
-- screen's edges again, which stand over the chat (/scfa/modules/lua/ui/game/paneldepth.lua).
do
    local fafCreateControls = CreateControls
    function CreateControls()
        fafCreateControls()
        local PanelDepth = import('/scfa/modules/lua/ui/game/paneldepth.lua')
        PanelDepth.Lift(controls.controlClusterGroup)
        PanelDepth.Lift(controls.statusClusterGroup)
    end
end
