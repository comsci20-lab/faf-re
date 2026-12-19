-- Engine hook (data/scfa, appended to FAF's /lua/ui/game/orders.lua, so this file's locals are FAF's): the attack-move
-- button for factories alone. FAF offers it to units that move, and a factory's rally point is an attack-move only from
-- Alt and the right button, which a touch screen doesn't have and the panel doesn't tell of. The engine gives factories
-- that same order from the button's click (CWldSessionCommands.cpp IssueScriptCommandForDrag): the engineers a factory
-- makes reclaim on their way to the rally point, and its troops stop and fight at their range. With any other unit
-- selected, the button and its order are FAF's.

--- Whether the attack-move is a rally point for these units: each one is a factory that has one. Units destroyed
--- meanwhile are left out, as FAF's CreateCommonOrders leaves them out.
function AttackMoveRallies(units)
    local alive = {}
    for _, unit in units do
        if not IsDestroyed(unit) then
            table.insert(alive, unit)
        end
    end
    local factories = EntityCategoryFilterDown(categories.STRUCTURE * categories.RALLYPOINT, alive)
    return not table.empty(factories) and table.getn(factories) == table.getn(alive)
end

local oldSetAvailableOrders = SetAvailableOrders
function SetAvailableOrders(availableOrders, availableToggles, newSelection)
    oldSetAvailableOrders(availableOrders, availableToggles, newSelection)
    local button = orderCheckboxMap['AttackMove']
    if button and newSelection and AttackMoveRallies(newSelection) then
        button:Enable()
    end
end

-- Target priority, built in from the Advanced target priorities mod (/scfa/modules/lua/ui/game/prioglass.lua): its
-- panel beside the fire-state choices and the selection's priority on the orders panel. Off with the option or while
-- the mod itself runs.
do
    local fafCreateFirestatePopup = CreateFirestatePopup
    local badge = false

    local function Prio()
        return import('/scfa/modules/lua/ui/game/prioglass.lua')
    end

    --- Draws the orders panel's priority badge again for the selection.
    function ScfaRefreshPriority()
        if badge then
            badge:Destroy()
            badge = false
        end
        if not controls.bg or not Prio().Wanted() then
            return
        end
        local ok, made = pcall(Prio().Badge, controls.bg, currentSelection)
        if ok then
            badge = made or false
            return badge
        else
            WARN('orders: target priority badge: ' .. tostring(made))
        end
    end

    CreateFirestatePopup = function(parent, selected)
        local popup = fafCreateFirestatePopup(parent, selected)
        if Prio().Wanted() then
            popup._scfaClose = function()
                ForkThread(function()
                    WaitSeconds(0)
                    if parent._popup == popup then
                        popup:Destroy()
                        parent._popup = nil
                    end
                end)
            end
            local ok, err = pcall(Prio().Attach, popup, currentSelection, controls.bg)
            if not ok then
                WARN('orders: target priority panel: ' .. tostring(err))
            end
        end
        return popup
    end

    local prioSetAvailableOrders = SetAvailableOrders
    function SetAvailableOrders(availableOrders, availableToggles, newSelection)
        prioSetAvailableOrders(availableOrders, availableToggles, newSelection)
        ScfaRefreshPriority()
    end
end
