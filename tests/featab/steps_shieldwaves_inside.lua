-- Shield waves seen from inside the largest dome of the base under siege ('shieldsiege' scene): the same view with the
-- waves on, off and on again, to tell the waves' light from the dome's own.
AB_PRESETS = {
    wide = { 95, 0.55, 0, 0, 4 },
    east = { 58, 0.34, 1.5, -2, 2 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_ShieldRipples 1', 'ren_Ui 0',
        "UI_Lua import('/lua/ui/game/gamemain.lua').HideGameUI('on')" }, 'wide' },
    { 'on', {}, 'east' },
    { 'off', { 'ren_ShieldRipples 0' }, 'east' },
    { 'again', { 'ren_ShieldRipples 1' }, 'east' },
}
