-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/rename.lua.
--
-- Remastered UI look (Options > Interface): the unit's new name is asked in the glass input dialog
-- (/scfa/modules/lua/ui/game/inputglass.lua); the name goes to the first selected unit, as FAF does.
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
    local fafShowRenameDialog = ShowRenameDialog

    function ShowRenameDialog(currentName)
        if not Remaster.Enabled() then
            return fafShowRenameDialog(currentName)
        end
        if dialog then
            return
        end
        dialog = import('/scfa/modules/lua/ui/game/inputglass.lua').Open('<LOC RENAME_0000>Enter New Name',
            currentName, function(newName)
                local unit = GetSelectedUnits()[1]
                if unit then
                    unit:SetCustomName(newName)
                end
            end)
        if dialog then
            dialog.OnClosed = function()
                dialog = nil
            end
        end
    end
end
