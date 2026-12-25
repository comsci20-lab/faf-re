-- Shield waves with a light, a medium and a heavy gun on three sides of one dome ('sizes' shooters): the ring of a hit
-- is wider and brighter the more damage it did. From above the dome, from the side, and off.
AB_PRESETS = {
    above = { 62, 1.3, 0, -9, 0 },
    side = { 58, 0.75, 0, -9, 0 },
    low = { 52, 0.42, 0.7, -9, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_ShieldRipples 1', 'ren_ShieldRipplesDebug 1', 'ren_Ui 0',
        "UI_Lua import('/lua/ui/game/gamemain.lua').HideGameUI('on')" }, 'above' },
    { 'above', {}, 'above' }, { 'side', {}, 'side' }, { 'low', {}, 'low' }, { 'above2', {}, 'above' },
    { 'off', { 'ren_ShieldRipples 0' }, 'above' },
}
