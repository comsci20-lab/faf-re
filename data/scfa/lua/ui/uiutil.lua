-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to
-- /lua/ui/uiutil.lua.
--
-- The rotate-skin key (UI_RotateSkin) calls RotateSkin, which calls SetCurrentSkin(name) without the override table
-- SetCurrentSkin reads (`overrideTable.faction_font_color`), so the key stopped with a Lua error. An empty table
-- is what "no overrides" means there.

do
    local OldSetCurrentSkin = SetCurrentSkin
    function SetCurrentSkin(skin, overrideTable)
        return OldSetCurrentSkin(skin, overrideTable or {})
    end
end

-- FAF's layout key lays the interface out again (SetCurrentLayout, then gamemain.lua's SetLayout). That pass anchors
-- a collapsed panel in the window again (an observer's economy panel in a replay came back empty) and makes the unit
-- view's ability frame anew at full opacity while the unit view stays faded out (an empty frame at the bottom of the
-- window). The UI Scale change keeps both as they were (/scfa/modules/lua/ui/uiscale.lua, KeepHud); so does the
-- layout key here.

-- Remastered UI look (/scfa/modules/lua/ui/remaster/remaster.lua): with the option on, a texture of the current skin
-- comes from the remastered set when it has one. FAF's own lookup runs first in any case: it reads the current skin,
-- so a SkinnableFile still follows a skin change, and the option's switch (which sets the skin again) reaches it.

do
    local OldUIFile = UIFile
    local Remaster = nil
    function UIFile(filespec, checkMods)
        local found = OldUIFile(filespec, checkMods)
        if not Remaster then
            Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
        end
        if Remaster.Enabled() then
            return Remaster.Lookup(filespec, GetCurrentSkinName()) or found
        end
        return found
    end
end

-- Remastered UI look: the design's typeface, Exo 2 (packed into scfa-ui.nx2 under fonts/), for the skin's text while
-- the option is on: semi-bold for body text, bold for titles and buttons. Text made with these fonts follows them, so
-- the option's switch (which sets the skin again) changes the text that is up.
do
    local OldSetCurrentSkin = SetCurrentSkin
    function SetCurrentSkin(skin, overrideTable)
        local result = OldSetCurrentSkin(skin, overrideTable)
        local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
        -- the panel frames and their glass follow the skin: they are looked at in the next frame
        local wake = rawget(_G, 'ScfaUi_QuietFrames')
        if wake then
            wake(true)
        end
        if Remaster.Enabled() and DiskGetFileInfo('/scfa/fonts/Exo2-SemiBold.ttf') then
            bodyFont:Set('Exo 2 SemiBold')
            titleFont:Set('Exo 2 Bold')
            buttonFont:Set('Exo 2 Bold')
            factionFont:Set('Exo 2 Bold')
            dialogButtonFont:Set('Exo 2 Bold')
        end
        return result
    end
end

do
    local OldSetCurrentLayout = SetCurrentLayout
    function SetCurrentLayout(layout)
        import('/scfa/modules/lua/ui/uiscale.lua').KeepHud(function()
            OldSetCurrentLayout(layout)
        end)
    end
end

-- Remastered UI look: FAF's confirmation dialog in a game as a glass window (/scfa/modules/lua/ui/game/quickglass.lua).
-- FAF's dialog is made as before; the frame pieces it makes are noted so the glass can stand in for them.
do
    local OldQuickDialog = QuickDialog
    function QuickDialog(parent, dialogText, button1Text, button1Callback, button2Text, button2Callback, button3Text,
                         button3Callback, destroyOnCallback, modalInfo)
        local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
        if not (Remaster.Enabled() and rawget(_G, 'ScfaUi_Svg') and SessionIsActive and SessionIsActive()) then
            return OldQuickDialog(parent, dialogText, button1Text, button1Callback, button2Text, button2Callback,
                button3Text, button3Callback, destroyOnCallback, modalInfo)
        end
        local frames = {}
        local OldNinePatch = CreateNinePatchStd
        CreateNinePatchStd = function(a, b, c, d, e)
            local made = OldNinePatch(a, b, c, d, e)
            table.insert(frames, made)
            return made
        end
        local ok, popup = pcall(OldQuickDialog, parent, dialogText, button1Text, button1Callback, button2Text,
            button2Callback, button3Text, button3Callback, destroyOnCallback, modalInfo)
        CreateNinePatchStd = OldNinePatch
        if not ok then
            error(popup, 0)
        end
        local dressed, why = pcall(import('/scfa/modules/lua/ui/game/quickglass.lua').Dress, popup, frames,
            { button1Text, button2Text, button3Text })
        if not dressed then
            WARN('scfa-re glass dialog: ' .. tostring(why))
        end
        return popup
    end
end
