-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/keymap/misckeyactions.lua.
--
-- Target priority (/scfa/modules/lua/ui/game/prioglass.lua): after a priority is set, from the panel or a hotkey, the
-- orders panel's badge is drawn again once the sim has synced it back (UnitData WepPriority, a beat or two later).
do
    local fafSetWeaponPriorities = SetWeaponPriorities
    function SetWeaponPriorities(prioritiesString, name, exclusive)
        fafSetWeaponPriorities(prioritiesString, name, exclusive)
        ForkThread(function()
            for _ = 1, 3 do
                WaitSeconds(0.2)
                local Orders = import('/lua/ui/game/orders.lua')
                if Orders.ScfaRefreshPriority then
                    Orders.ScfaRefreshPriority()
                end
            end
        end)
    end
end
