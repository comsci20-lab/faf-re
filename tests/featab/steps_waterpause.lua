-- The simulated water paused: the view zooms across the sizes the result's cells take (0.5 to 4 units) and back, and
-- pans; the picture must stay still within a step and the swell in place from one zoom to the next.
AB_PRESETS = {
    near = { 120, 1.4, 0, -100, -60 },
    half = { 450, 1.5, 0, -100, -60 },
    far = { 1100, 1.5, 0, -160, 160 },
    pan = { 450, 1.5, 0, -300, -120 },
}
AB_STEPS = {
    { 'warm', { 'ren_WaterSim 1', 'ren_Weather 0', 'ren_HdrAutoExposure 0' }, 'near' },
    { 'near', {}, 'near' },
    { 'half', {}, 'half' },
    { 'far', {}, 'far' },
    { 'pan', {}, 'pan' },
    { 'half2', {}, 'half' },
}
