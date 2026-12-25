-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/lobby/UnitsManager.lua, so this file's globals are FAF's.
--
-- The unit restrictions window in the updated look is the design's (/scfa/modules/lua/ui/room/restrictglass.lua).

do
    local ScfaCreateDialog = CreateDialog
    CreateDialog = function(parent, initial, OnOk, OnCancel, isHost)
        if import('/scfa/modules/lua/ui/game/glasswin.lua').Available() then
            local window = import('/scfa/modules/lua/ui/room/restrictglass.lua')
            local ok, why = pcall(window.Open, parent, initial, OnOk, OnCancel, isHost, function()
                ScfaCreateDialog(parent, initial, OnOk, OnCancel, isHost)
            end)
            if ok then
                return
            end
            WARN('RESTRICTIONS: the updated window failed: ' .. tostring(why))
            pcall(window.Abandon)
        end
        return ScfaCreateDialog(parent, initial, OnOk, OnCancel, isHost)
    end
end
