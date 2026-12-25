-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/game/factionselect.lua, so this file's locals are FAF's.
--
-- Remastered UI look (Options > Interface): a mission's choice of a side is the design's window
-- (/scfa/modules/lua/ui/game/factionglass.lua). What a choice does is as in FAF's.
do
    local function Chosen(key)
        GetCursor():Hide()
        PlaySound(Sound({ Bank = 'Interface', Cue = 'UI_Menu_MouseDown' }))
        if Prefs.GetOption('skin_change_on_start') ~= 'no' then
            local factions = import('/lua/factions.lua')
            local skin = factions.Factions[factions.FactionIndexMap[key]].DefaultSkin
            if skin then
                UIUtil.SetCurrentSkin(skin)
            end
        end
        SimCallback({ Func = 'FactionSelection', Args = { Faction = key } })
    end

    local fafRequestPlayerFaction = RequestPlayerFaction
    function RequestPlayerFaction()
        if import('/scfa/modules/lua/ui/game/glasswin.lua').Available() then
            local window = import('/scfa/modules/lua/ui/game/factionglass.lua')
            local ok, why = pcall(window.Open, factionData, Chosen)
            if ok then
                GetCursor():Show() -- the mission's opening scene hides it
                return
            end
            WARN('FACTION CHOICE: the updated window failed: ' .. tostring(why))
            pcall(window.Abandon)
        end
        fafRequestPlayerFaction()
    end
end
