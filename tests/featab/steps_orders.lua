-- Order lines and range rings over grass and snow (the orders scene, everything selected, Shift held): the ground
-- interface on, off, and the plain picture without the passes that drew over them.
LOOK = { 'ren_Weather 0', 'ren_Grass 1', 'range_RenderSelected true', 'ren_GroundInterface 1' }
AB_PRESETS = {
    mid = { 45, 1.0, 0, 0, 2 },
    low = { 26, 0.6, 0, 0, 4 },
    high = { 120, 1.3, 0, 0, 2 },
}
AB_STEPS = {
    { 'warm', LOOK, 'mid' },
    { 'mid_on', {}, 'mid' },
    { 'mid_off', { 'ren_GroundInterface 0' }, 'mid' },
    { 'low_off', {}, 'low' },
    { 'low_on', { 'ren_GroundInterface 1' }, 'low' },
    { 'high_on', {}, 'high' },
    { 'high_off', { 'ren_GroundInterface 0' }, 'high' },
}
