-- Shield waves over a base under siege ('shieldsiege' scene), for pictures: the interface is hidden, the camera goes
-- round the base low, and the last step is the same view without the waves.
AB_PRESETS = {
    wide = { 95, 0.55, 0, 0, 4 },
    south = { 62, 0.38, 0, 0, 6 },
    east = { 58, 0.34, 1.5, -2, 2 },
    north = { 66, 0.42, 3.1, 0, 0 },
    west = { 56, 0.3, 4.6, 2, 2 },
    over = { 80, 1.2, 0.4, 0, 2 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_ShieldRipples 1', 'ren_ShieldRipplesDebug 1', 'ren_Ui 0',
        "UI_Lua import('/lua/ui/game/gamemain.lua').HideGameUI('on')" }, 'wide' },
    { 'wide', {}, 'wide' }, { 'south', {}, 'south' }, { 'east', {}, 'east' }, { 'north', {}, 'north' },
    { 'west', {}, 'west' }, { 'over', {}, 'over' },
    { 'off', { 'ren_ShieldRipples 0' }, 'south' },
}
