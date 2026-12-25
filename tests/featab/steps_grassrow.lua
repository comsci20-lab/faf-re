-- The Grass row in Options: how often it is listed and in which place, then the row's value alone switches the grass,
-- with the picture before, after and on again, and the Options window open.
AB_PRESETS = { close = { 24, 0.8, 0, 0, 4 } }
local kList = "UI_Lua local d = import('/lua/options/optionslogic.lua').GetOptionsData() for tab, page in d do "
    .. "for i, item in page.items or {} do if item.key == 'grass_tufts' or item.key == 'wreck_glow' or item.key == 'ground_relief' "
    .. "then LOG('FEATAB: row ' .. item.key .. ' in ' .. tostring(tab) .. ' at ' .. i .. ' after ' .. tostring(page.items[i-1] and page.items[i-1].key)) end end end "
    .. "LOG('FEATAB: rows listed')"
local function Set(value)
    return "UI_Lua local o = import('/lua/options/optionslogic.lua') local all = table.deepcopy(o.GetCurrent()) "
        .. "all.grass_tufts = " .. value .. " o.SetCurrent(all) LOG('FEATAB: grass_tufts ' .. " .. value .. ")"
end
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', kList }, 'close' },
    { 'saved', { 'ren_Grass' }, 'close' },
    { 'row_off', { Set(0), 'ren_Grass' }, 'close' },
    { 'row_on', { Set(1), 'ren_Grass' }, 'close' },
    { 'window', { "UI_Lua import('/scfa/modules/lua/ui/game/gamemenu.lua').OpenOptions()" }, 'close' },
}
