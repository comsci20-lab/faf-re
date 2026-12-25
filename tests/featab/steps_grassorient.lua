-- Does grass grow on the grass layers: each view with grass off, then the tufts in magenta (ren_GrassDebug), from the
-- play, low and close views of steps_grass_vis.lua.
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    low = { 22, 0.22, 200, -15, 10 },
    play = { 60, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Grass 0', 'ren_GrassDebug 0', 'ren_Weather 0' }, 'play' },
    { 'off_play', {}, 'play' },
    { 'off_low', {}, 'low' },
    { 'off_close', {}, 'close' },
    { 'dbg_close', { 'ren_Grass 1', 'ren_GrassDebug 1' }, 'close' },
    { 'dbg_low', {}, 'low' },
    { 'dbg_play', {}, 'play' },
}
