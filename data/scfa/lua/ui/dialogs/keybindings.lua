-- Engine hook (data/scfa, registered as a hook directory): appended to /lua/ui/dialogs/keybindings.lua.
--
-- Added in our engine implementation: in a game, the key-bindings hotkey opens what the game menu's Key bindings opens
-- (/scfa/lua/ui/game/tabs.lua): our Key bindings window where gamemenu.lua's OwnOptions says so, FAF's own dialog
-- otherwise. Pressed again, it closes that window; over another
-- options window it shows Key bindings instead.
do
    local baseCreateUI = CreateUI

    function CreateUI()
        if SessionIsActive() then
            local ok, opened = pcall(function()
                local GameMenu = import('/scfa/modules/lua/ui/game/gamemenu.lua')
                if not GameMenu.OwnOptions() then
                    return false
                end
                local open = GameMenu.CurrentOptions()
                if open and open.view and open.view.tab == 'keys' then
                    open:Close()
                    return true
                end
                return GameMenu.OpenOptions('keys') and true or false
            end)
            if ok and opened then
                return
            end
        end
        return baseCreateUI()
    end
end
