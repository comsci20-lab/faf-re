-- Engine hook (data/scfa, appended to FAF's /lua/ui/game/tabs.lua, so this file's locals are FAF's): the game's
-- menu tab opens the menu in the launcher's look (/scfa/modules/lua/ui/game/gamemenu.lua) with FAF's own entries
-- and actions, and its Options and Key bindings open the launcher's options page. /fafmenu keeps FAF's drop-down.
do
    local fafBuildContent = BuildContent
    local fafCollapseWindow = CollapseWindow
    local fafOptions = actions.Options
    local fafKeyBindings = actions.KeyBindings

    local function Wanted()
        return not HasCommandLineArg('/fafmenu')
    end

    local function MenuTab()
        for _, tab in (controls.tabs or {}) do
            if tab.Data and tab.Data.content == 'main' then
                return tab
            end
        end
        return nil
    end

    -- Which of FAF's menus this game has, as FAF's BuildContent picks it.
    local function Entries()
        local tableID = 'singlePlayer'
        if HasCommandLineArg('/gpgnet') then
            tableID = 'gpgnet'
        elseif SessionIsMultiplayer() then
            tableID = 'lan'
        elseif GameMain.GetReplayState() then
            tableID = 'replay'
        end
        local list = {}
        local ranked = sessionInfo and sessionInfo.Options and sessionInfo.Options.Ranked
        -- Multiplayer saves (issue #575): every active player votes, so a multiplayer game gets a Save entry when every
        -- player's engine supports it.
        if tableID ~= 'singlePlayer' and tableID ~= 'replay' then
            local ok, available = pcall(function() return import('/scfa/modules/lua/ui/game/savevote.lua').Available() end)
            if ok and available then
                table.insert(list, { action = 'ScfaSaveVote', label = 'Save game (every player agrees)' })
            end
        end
        for _, entry in (menus.main[tableID] or {}) do
            if not ranked or not entry.hideWhenRanked then
                -- FAF says "Exit to Windows", which a phone has not.
                if rawget(_G, 'ScfaLogs_Share') and (entry.action == 'ExitSPGame' or entry.action == 'ExitMPGame') then
                    entry = { action = entry.action, label = 'Exit the game', disableOnGameOver = entry.disableOnGameOver }
                end
                table.insert(list, entry)
            end
        end
        -- The logs for a bug report where the game has no log folder to open (Android's engine has ScfaLogs_Share),
        -- before Return.
        if rawget(_G, 'ScfaLogs_Share') then
            local at = table.getn(list) + 1
            if at > 1 and list[at - 1].action == 'Return' then
                at = at - 1
            end
            table.insert(list, at, { action = 'ScfaShareLogs', label = 'Share log' })
        end
        return list
    end

    actions.ScfaSaveVote = function()
        import('/scfa/modules/lua/ui/game/savevote.lua').Request()
    end

    actions.ScfaShareLogs = function()
        local ok, why = ScfaLogs_Share()
        if not ok then
            WARN('GAME MENU: the logs weren\'t shared: ' .. tostring(why))
        end
    end

    local function DiplomacyTab(checked)
        for _, tab in (controls.tabs or {}) do
            if tab.Data and tab.Data.content == 'diplomacy' then
                tab:SetCheck(checked, true)
            end
        end
    end

    function BuildContent(contentID)
        if contentID ~= 'diplomacy' then
            local okd, Diplomacy = pcall(import, '/scfa/modules/lua/ui/game/diplglass.lua')
            if okd and Diplomacy.Current() then
                Diplomacy.Close()
            end
        end
        -- Updated UI visuals: diplomacy is a glass panel of its own (/scfa/modules/lua/ui/game/diplglass.lua)
        if contentID == 'diplomacy' and import('/scfa/modules/lua/ui/remaster/remaster.lua').Enabled() then
            local ok, why = pcall(function()
                if controls.contentGroup then
                    fafCollapseWindow()
                end
                local panel = import('/scfa/modules/lua/ui/game/diplglass.lua').Open(function()
                    DiplomacyTab(false)
                end)
                DiplomacyTab(panel and true or false)
            end)
            if ok then
                return
            end
            WARN('diplomacy: falling back to FAF\'s panel: ' .. tostring(why))
        end
        if contentID == 'main' and Wanted() then
            local ok, why = pcall(function()
                local GameMenu = import('/scfa/modules/lua/ui/game/gamemenu.lua')
                local tab = MenuTab()
                local menu = GameMenu.Open(Entries(), actions, function()
                    local menuTab = MenuTab()
                    if menuTab then
                        menuTab:SetCheck(false, true)
                    end
                end, gameOver)
                if tab then
                    tab:SetCheck(menu and true or false, true)
                end
            end)
            if ok then
                return
            end
            WARN('GAME MENU: falling back to FAF\'s menu: ' .. tostring(why))
        end
        return fafBuildContent(contentID)
    end

    --- An open diplomacy window is built again in the look just chosen (Updated UI visuals switched in a game).
    function ScfaReopenDiplomacy()
        local okd, Diplomacy = pcall(import, '/scfa/modules/lua/ui/game/diplglass.lua')
        if okd and Diplomacy.Current() then
            Diplomacy.Close(true) -- quiet: the tab stays checked for the window built next
        elseif activeTab ~= 'diplomacy' then
            return false
        end
        BuildContent('diplomacy') -- FAF's closes its own window first
        return true
    end

    function CollapseWindow(callback)
        local okd, Diplomacy = pcall(import, '/scfa/modules/lua/ui/game/diplglass.lua')
        if okd and Diplomacy.Current() then
            Diplomacy.Close()
            if callback then
                callback()
            end
            return
        end
        local ok, GameMenu = pcall(import, '/scfa/modules/lua/ui/game/gamemenu.lua')
        local menu = ok and GameMenu.Current()
        if menu then
            menu:Close()
            if callback then
                callback()
            end
            return
        end
        return fafCollapseWindow(callback)
    end

    actions.Options = function()
        if Wanted() and import('/scfa/modules/lua/ui/game/gamemenu.lua').OpenOptions() then
            return
        end
        fafOptions()
    end
    actions.KeyBindings = function()
        if Wanted() and import('/scfa/modules/lua/ui/game/gamemenu.lua').OpenOptions('keys') then
            return
        end
        fafKeyBindings()
    end
end

-- Touch screens (issue #480): what FAF's tabs show, FAF's drop-down of the Menu (with /fafmenu) or the diplomacy, is
-- what the player opened, which no piece of the touch scheme Griff's may cover (/scfa/modules/lua/ui/griff/opened.lua).
-- The game menu above is one of the launcher's dialogs, which opened.lua finds itself. Where another content was open,
-- FAF first folds that one away and builds this one after: either way FAF holds a content now.
do
    local touchBuildContent = BuildContent
    function BuildContent(contentID)
        touchBuildContent(contentID)
        if rawget(_G, 'Griff_Wanted') and Griff_Wanted() and controls.contentGroup then
            import('/scfa/modules/lua/ui/griff/opened.lua').Add(controls.contentGroup)
        end
    end
end

-- Updated UI visuals (Options > Interface): the mode strip under the top menu (Tracking, Build Mode, Score) is a glass
-- plate (/scfa/modules/lua/ui/game/modestrip.lua) hung where FAF hangs its strip; FAF keeps the modes. Built again
-- with the tabs' layout, which the option's switch lays out anew.
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
    local fafUpdateModeDisplay = UpdateModeDisplay
    local fafSetLayout = SetLayout
    local strip = false

    function UpdateModeDisplay()
        if strip then
            strip:Destroy()
            strip = false
        end
        if not Remaster.Enabled() then
            return fafUpdateModeDisplay()
        end
        if controls.modeDisplay then
            controls.modeDisplay:Destroy()
            controls.modeDisplay = false
        end
        if table.getsize(modes) == 0 or not controls.parent or not controls.bgBottom then
            return
        end
        local bottom = controls.bgBottom
        strip = import('/scfa/modules/lua/ui/game/modestrip.lua').Build(controls.parent, modes, function()
            return bottom.Bottom() + math.floor(ScfaModeGap * import('/scfa/modules/lua/ui/remaster/glass.lua').Px())
        end)
    end

    function SetLayout()
        fafSetLayout()
        if table.getsize(modes) > 0 then
            UpdateModeDisplay()
        end
    end

    --- Design pixels from the bottom of the top menu's lower piece to the strip.
    ScfaModeGap = -3
end
