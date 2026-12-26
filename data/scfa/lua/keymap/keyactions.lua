-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/keymap/keyactions.lua.
--
-- The window with the player's hotbuild sets (/scfa/modules/lua/ui/game/hotbuildglass.lua), without a key at first.
keyActions['scfa_hotbuild_sets'] = {
    action = 'UI_Lua import("/scfa/modules/lua/ui/game/hotbuildglass.lua").Show()',
    category = 'ui',
}
