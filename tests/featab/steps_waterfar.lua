-- The water from strategic zooms down: does it move all over the view, or only in the simulation's window?
AB_PRESETS = {
    far = { 1600, 1.45, 0, -160, 166 },
    half = { 700, 1.3, 0, -160, 166 },
    near = { 300, 1.1, 0, -60, 166 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_WaterSwell 40' }, 'far' },
    { 'far', {}, 'far' },
    { 'far_noswell', { 'ren_WaterSwell 0' }, 'far' },
    { 'half', { 'ren_WaterSwell 40' }, 'half' },
    { 'near', {}, 'near' },
}
