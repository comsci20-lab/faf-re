-- Ships' wakes, splashes and foam as the water's cells grow with the view (the navalbattle scene, no pause).
AB_PRESETS = {
    near = { 180, 1.3, 0, 0, 0 },
    two = { 520, 1.4, 0, 0, 0 },
    far = { 1000, 1.45, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0' }, 'near' },
    { 'near', {}, 'near' },
    { 'two', {}, 'two' },
    { 'far', {}, 'far' },
}
