-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/keymap/hotbuild.lua.
--
-- Hotbuild sets (/scfa/modules/lua/ui/game/hotbuildsets.lua): what a press of a set's key does. It is here because it
-- shares FAF's cycle: the row of pictures, the time after which it starts over, and the Shift and Alt versions.

--- The key of `set` was pressed: selected engineers take its next row, factories build the row of their layer and tech.
function ScfaPress(set)
    local selection = GetSelectedUnits()
    if not selection then
        return
    end
    local Sets = import('/scfa/modules/lua/ui/game/hotbuildsets.lua')
    local shift = IsKeyDown('Shift')
    local modifier = shift and 'Shift' or IsKeyDown('MENU') and 'Alt' or ''
    hideCycleMap()
    local engineers = EntityCategoryFilterDown(categories.ENGINEER - categories.STRUCTURE + categories.xrl0403, selection)
    if not table.empty(engineers) then
        local _, _, buildable = GetUnitCommandData(selection)
        local presses = Sets.Presses(set, string.lower(engineers[1]:GetBlueprint().General.FactionName),
            EntityCategoryGetUnitList(ModifyBuildables(buildable, selection)))
        local count = table.getn(presses)
        if count == 0 then
            return
        end
        local icons = {}
        for i, press in presses do
            icons[i] = press.icon
        end
        cycleUnits(count, Sets.ActionOf(set), icons, selection, modifier)
        hotbuildCyclePreview()
        local press = presses[cyclePos]
        ClearBuildTemplates()
        CommandMode.StartCommandMode('build', { name = press.unit })
        if press.data then
            SetActiveBuildTemplate(press.data)
        end
        return
    end

    local units = TranslateExFacUnits(selection) or selection
    local orders = Sets.Orders(set, units, shift and 5 or 1, function(group)
        local _, _, buildable = GetUnitCommandData(group)
        return EntityCategoryGetUnitList(buildable)
    end)
    -- one order for the whole selection goes to it as it is; else each group is selected for its own
    local whole = units == selection and table.getn(orders) == 1 and
        table.getn(orders[1].units) == table.getn(selection)
    for _, order in orders do
        if not whole then
            SelectUnits(order.units)
        end
        for _, item in order.items do
            IssueBlueprintCommand('UNITCOMMAND_BuildFactory', item.id, item.count)
        end
    end
    if orders[1] then
        if not whole then
            SelectUnits(selection)
        end
        Construction.RefreshUI()
    end
end
