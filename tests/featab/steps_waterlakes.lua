-- Water at several heights on one small map (lakes at their own levels), from the whole map down to one shore.
AB_PRESETS = {
    far = { 400, 1.45, 0, 0, 0 },
    half = { 160, 1.1, 0, 0, 0 },
    near = { 70, 0.8, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_WaterSwell 40' }, 'far' },
    { 'far', {}, 'far' }, { 'half', {}, 'half' }, { 'near', {}, 'near' },
}
