-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/game/objectives2.lua, so this file's locals are FAF's.
--
-- Remastered UI look (Options > Interface): a mission's objectives are a list in the design's panel
-- (/scfa/modules/lua/ui/game/objectivepanel.lua). FAF makes and updates its signs, and each time it has laid them out the
-- panel takes them over; a sign's tooltip is the game's own.
do
    local failed = false
    local function On()
        return not failed and controls.bg and import('/scfa/modules/lua/ui/remaster/remaster.lua').Enabled()
    end

    local function Panel()
        return import('/scfa/modules/lua/ui/game/objectivepanel.lua')
    end

    -- The look changed under signs that were made for the other one: they are made again.
    local function Again()
        Panel().Remove(controls)
        for tag, item in controls.objItems do
            if item then
                item:Destroy()
            end
            controls.objItems[tag] = nil
        end
        local squads = {}
        for id, button in controls.squads or {} do
            squads[id] = button.btn.Data
            button:Destroy()
            controls.squads[id] = nil
        end
        UpdateObjectiveItems(true)
        AddPingGroups(squads)
    end

    local fafSetLayout = SetLayout
    local function Place()
        if not On() or import('/lua/ui/game/gamemain.lua').IsNISMode() then
            return
        end
        local ok, why = pcall(function() Panel().Layout(controls) end)
        if not ok then
            failed = true
            WARN('OBJECTIVES: the updated panel failed, the game\'s own row is used: ' .. tostring(why))
            fafSetLayout() -- its frames and signs, some of them changed already, as they were
            pcall(Again)
        end
    end

    local look = nil
    function SetLayout()
        fafSetLayout()
        if not controls.bg then
            return
        end
        local now = On() and true or false
        if look ~= nil and look ~= now then
            look = now
            Again()
        end
        look = now
        Place()
    end

    local fafLayoutObjectiveItems = LayoutObjectiveItems
    function LayoutObjectiveItems()
        fafLayoutObjectiveItems()
        Place()
    end

    local fafLayoutSquads = LayoutSquads
    function LayoutSquads()
        fafLayoutSquads()
        Place()
    end

    local fafCreateTooltip = CreateTooltip
    function CreateTooltip(parentControl, objData, container)
        if not On() then
            return fafCreateTooltip(parentControl, objData, container)
        end
        Tooltip.CreateMouseoverDisplay(parentControl, { text = LOC(objData.title) or LOC(objData.Name) or '',
            body = LOC(objData.description) or '' }, nil, true, nil, true) -- also with tooltips off, as FAF's
        local panel = controls.bg.scfaPanel
        Tooltip.ScfaBeside(panel and panel.list or controls.objectiveContainer, parentControl)
    end

    local fafDestroyTooltip = DestroyTooltip
    function DestroyTooltip()
        fafDestroyTooltip()
        if On() then
            Tooltip.DestroyMouseoverDisplay()
        end
    end

    local fafToggleObjectives = ToggleObjectives
    function ToggleObjectives(state)
        fafToggleObjectives(state)
        if On() then
            Panel().Shown(controls)
        end
    end
end
