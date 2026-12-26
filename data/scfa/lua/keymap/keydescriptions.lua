-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/keymap/keydescriptions.lua.
--
-- The names of the player's hotbuild sets (/scfa/modules/lua/ui/game/hotbuildsets.lua) and of their window in Key
-- Bindings.
keyDescriptions['scfa_hotbuild_sets'] = '<LOC scfa_hot_0040>Open the hotbuild sets'
for _, set in import('/lua/user/prefs.lua').GetFromCurrentProfile('scfa_hotbuild_sets') or {} do
    keyDescriptions['scfa_hotbuild_' .. set.id] = LOC('<LOC scfa_hot_0001>Hotbuild set') .. ': ' .. set.name
end
