-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/dialogs/saveload.lua, so this file's locals are FAF's.
--
-- The save and load dialogs in the updated look are the design's window (/scfa/modules/lua/ui/game/saveglass.lua); in the
-- original look they fit a window with fewer units than they are large, as a phone's: their buttons were under its lower
-- edge.

do
    local Fitted = import('/scfa/modules/lua/ui/uiscale.lua').Fitted
    local kWidth, kHeight = 740, 620 -- FAF's panel with the brackets around it

    local ScfaCreateDialog = CreateDialog
    CreateDialog = function(over, isLoad, callback, exitBehavior, fileType)
        -- without `over` it is a menu screen of its own, with the menu's background
        if over then
            local ok, made = pcall(function()
                if not import('/scfa/modules/lua/ui/game/glasswin.lua').Available() then
                    return false
                end
                return import('/scfa/modules/lua/ui/game/saveglass.lua').Open(over, isLoad, callback, exitBehavior, fileType)
            end)
            if ok and made then
                return made
            elseif not ok then
                WARN('SAVE DIALOG: the updated dialog failed: ' .. tostring(made))
                pcall(import('/scfa/modules/lua/ui/game/saveglass.lua').Abandon)
            end
        end
        return Fitted(kWidth, kHeight, function()
            return ScfaCreateDialog(over, isLoad, callback, exitBehavior, fileType)
        end)
    end
end
