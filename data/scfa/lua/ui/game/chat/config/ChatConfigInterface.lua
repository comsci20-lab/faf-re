-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/chat/config/ChatConfigInterface.lua.
--
-- The chat settings in the updated look (/scfa/modules/lua/ui/game/chatsetglass.lua); FAF's own window stands in when
-- the look is off or the other can't be drawn.
do
    local fafOpen, fafClose, fafToggle = Open, Close, Toggle
    local win = false

    function Open()
        if win then
            return
        end
        local ok, made = pcall(function()
            if not import('/scfa/modules/lua/ui/game/glasswin.lua').Available() then
                return false
            end
            import('/lua/ui/game/chat/config/ChatConfigController.lua').Cancel() -- the draft starts from what is in use
            import('/lua/ui/game/multifunction.lua').CloseMapDialog()
            return import('/scfa/modules/lua/ui/game/chatsetglass.lua').Open(function() win = false end)
        end)
        if ok and made then
            win = made
            return
        elseif not ok then
            WARN('CHAT SETTINGS: the updated window failed: ' .. tostring(made))
            pcall(import('/scfa/modules/lua/ui/game/chatsetglass.lua').Abandon)
        end
        fafOpen()
    end

    function Close()
        if win then
            win.Close()
            win = false
        end
        fafClose()
    end

    function Toggle()
        if win then
            win.Cancel()
        elseif not import('/scfa/modules/lua/ui/game/glasswin.lua').Available() then
            fafToggle()
        else
            Open()
        end
    end
end
