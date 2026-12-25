-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/notify/customiser.lua, so this file's locals are FAF's.
--
-- Notify Management fits a window with fewer units than it is large, as a phone's: its buttons were out of reach.
-- Remastered UI look (Options > Interface): it is the design's window (/scfa/modules/lua/ui/game/notifyglass.lua).
do
    -- FAF's window writes a new message into the table of the original ones: this copy keeps them.
    local kDefaults = table.deepcopy(defaultMessageTable)
    local glass = false

    local function OpenGlass()
        local Window = import('/scfa/modules/lua/ui/game/notifyglass.lua')
        if not import('/scfa/modules/lua/ui/game/glasswin.lua').Available() then
            return false
        end
        local ok, win = pcall(Window.Open, {
            Messages = function() return notifyOptions() end,
            names = clarityTable,
            factions = factions,
            Default = function(category, source)
                return kDefaults[category] and kDefaults[category][source] or ''
            end,
            Change = function(category, source, text)
                local messages = table.deepcopy(notifyOptions())
                messages[category][source] = text
                SavePrefs(messages)
            end,
            Reset = function() SavePrefs(table.deepcopy(kDefaults)) end,
            OnClosed = function() glass = false end,
        })
        if not ok then
            WARN('NOTIFY: the updated window failed: ' .. tostring(win))
            pcall(Window.Abandon)
            return false
        end
        glass = win
        return true
    end

    local fafCloseUI = CloseUI
    function CloseUI()
        if glass then
            glass.Cancel()
        end
        fafCloseUI()
    end

    local fafCreateUI = CreateUI
    function CreateUI()
        if glass then
            CloseUI()
            return
        end
        if not popup and OpenGlass() then
            return
        end
        import('/scfa/modules/lua/ui/uiscale.lua').Fitted(1040, 790, function()
            fafCreateUI()
            return popup
        end)
    end
end
