-- Engineers building (the build scene, all units selected): the build beams' lights on the ground, the order lines
-- with the grass on and off, then the grass up close with its default wind (blade texture, blinking).
LOOK = { 'ren_Weather 0', 'ren_Grass 1' }
AB_PRESETS = {
    mid = { 40, 1.0, 0, 0, 4 },
    near = { 14, 0.8, 0, -6, 2 },
}
AB_STEPS = {
    { 'warm', LOOK, 'mid' },
    { 'mid', {}, 'mid' },
    { 'mid_nograss', { 'ren_Grass 0' }, 'mid' },
    { 'mid_grass', { 'ren_Grass 1' }, 'mid' },
    { 'near', {}, 'near' },
}
