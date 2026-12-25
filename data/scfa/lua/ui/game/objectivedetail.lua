-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/game/objectivedetail.lua, so this file's locals are FAF's.
--
-- Remastered UI look (Options > Interface): the objectives, or outside a mission the map and the game's options, are the
-- design's window (/scfa/modules/lua/ui/game/missionglass.lua) with the transmission log beside them.
do
    local function Shown()
        return GUI.bg and not IsDestroyed(GUI.bg) and not GUI.bg:IsHidden()
    end

    local function Glass(tag)
        -- FAF's window opened before the look changed closes itself
        return not Shown() and import('/scfa/modules/lua/ui/game/missionglass.lua').Toggle({ tab = 'objectives', tag = tag,
            campaign = isCampaign })
    end

    local fafToggleDisplay = ToggleDisplay
    function ToggleDisplay()
        if not Glass() then
            fafToggleDisplay()
        end
    end

    local fafOpenToElement = OpenToElement
    function OpenToElement(id)
        if not Glass(id) then
            fafOpenToElement(id)
        end
    end
end
