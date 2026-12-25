-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/lobby/presets.lua, so this file's locals are FAF's.
--
-- The lobby's presets fit a window with fewer units than they are large, as a phone's: their buttons were out of reach.
do
    local fafCreateUI = CreateUI
    function CreateUI(parent)
        import('/scfa/modules/lua/ui/uiscale.lua').Fitted(620, 550, function()
            fafCreateUI(parent)
            return GUI:GetParent()
        end)
    end

    -- The lobby saves the "last game" preset right before it launches: a preset that can't be saved must not keep the
    -- player in the room while the others play.
    local fafSaveLastGamePreset = SaveLastGamePreset
    function SaveLastGamePreset()
        local ok, problem = pcall(fafSaveLastGamePreset)
        if not ok then
            WARN("the last game's preset wasn't saved: " .. tostring(problem))
        end
    end
end
