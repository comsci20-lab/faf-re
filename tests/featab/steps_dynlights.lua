-- Dynamic lights (ren_DynLights) over a meadow with grass: scene 'lights' (engineers reclaiming a clump of trees,
-- beam and bolt defences firing). The lights go on first, while the trees last: a near view, a slow tilt up to the
-- horizon and back (a light must keep its reach and the grass under it), then the same views without the lights.
AB_PRESETS = {
    play = { 48, 1.1, 0, 0, 2 }, near = { 24, 0.9, 0, 0, 7 }, flat = { 24, 0.28, 0, 0, 7 },
    tilt = { 24, 0.28, 0, 0, 7, 5 }, back = { 24, 0.9, 0, 0, 7, 5 }, guns = { 26, 0.8, 0, 0, -8 },
    gunsflat = { 26, 0.25, 0, 0, -8, 5 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1', 'ren_DynLights 3', 'ren_DynLightsLog 30' }, 'near' },
    { 'on_near', {}, 'near' }, { 'on_tilt', {}, 'tilt' }, { 'on_back', {}, 'back' }, { 'on_play', {}, 'play' },
    { 'noshadow_play', { 'ren_DynLightsFieldShadows 0' }, 'play' }, { 'noshadow_near', {}, 'near' },
    { 'off_near', { 'ren_DynLights 0', 'ren_DynLightsFieldShadows 1' }, 'near' }, { 'off_guns', {}, 'guns' },
    { 'on_guns', { 'ren_DynLights 3' }, 'guns' }, { 'on_gunsflat', {}, 'gunsflat' },
    { 'end', { 'ren_DynLights 0', 'ren_DynLightsLog 0' }, 'play' },
}
