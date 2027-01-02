-- How far down the lines of a closed chat reach: to where the chat's messages end, or over the battle's panels there.

-- The panels at the screen's bottom that hold words and pictures, shown or not: the unit view comes and goes with the
-- mouse, and lines that moved with it could not be read.
local function Panels()
    return {
        import('/lua/ui/game/unitview.lua').controls.bg,
        import('/lua/ui/game/orders.lua').controls.bg,
        import('/lua/ui/game/construction.lua').controls.constructionGroup,
    }
end

--- The bottom edge of the lines that stand at `lines`, in pixels. Each panel moved for can leave them on the next.
function Bottom(lines)
    local bottom, left, right = lines.Bottom(), lines.Left(), lines.Right()
    local panels = Panels()
    for _ = 1, 3 do
        for _, panel in panels do
            if type(panel) == 'table' and not IsDestroyed(panel) and panel.Left() < right and panel.Right() > left and
                panel.Top() < bottom and panel.Bottom() > bottom then
                bottom = panel.Top()
            end
        end
    end
    return math.max(bottom, 0)
end
