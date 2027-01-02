-- The battle's panels stand over the chat. FAF draws the chat's lines and window from depth 1 to about 30 and its
-- panels from 3 to about 20, so where the chat lay on a panel the two were drawn into each other. The panels that can
-- meet it (unit view, minimap, orders and construction, economy, score) are lifted together, which keeps their order
-- among themselves, and stay under what FAF puts at 100 and more (avatars, tabs, the unit description).

local kLift = 40

--- Lifts a panel from the depth FAF gives it; its parts follow it. Once per panel, and again where FAF set its depth
--- anew (borders.lua, for each layout).
function Lift(panel)
    if type(panel) == 'table' and not IsDestroyed(panel) and panel.Depth() < kLift then
        panel.Depth:Set(panel.Depth() + kLift)
    end
end

--- Lifts every panel the battle's interface has just made.
function LiftAll()
    local borders = import('/lua/ui/game/borders.lua').controls
    Lift(borders.controlClusterGroup)
    Lift(borders.statusClusterGroup)
    Lift(import('/lua/ui/game/unitview.lua').controls.bg)
    Lift(import('/lua/ui/game/minimap.lua').controls.displayGroup)
    Lift(import('/lua/ui/game/score.lua').controls.bg)
end
