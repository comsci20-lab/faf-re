-- Craters and burnt ground (ren_HitMarks) while the 'shelling' scene fires, then once it is quiet: against the game's
-- own scorch (marks off while firing), from play height, close, very close, low and from far out, the bowl's depth
-- off and on, the grass on the marks and off them.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = {
    play = { 48, 1.1, 0, 0, 2 },
    close = { 14, 0.8, 0, 2, 0 },
    near = { 7, 1.0, 0, 0, 2 },
    low = { 30, 0.35, 0, 0, 0 },
    far = { 150, 1.3, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_HitMarks 1' }, 'play' },
    { 'firing', {}, 'play' }, { 'firing_own', { 'ren_HitMarks 0' }, 'play' }, { 'firing3', { 'ren_HitMarks 1' }, 'play' },
    { 'firing4', {}, 'play' }, { 'firing5', {}, 'play' }, { 'quiet', {}, 'play' }, { 'quiet2', {}, 'play' },
    { 'close', {}, 'close' }, { 'near', {}, 'near' },
    { 'near_flat', { 'ren_HitMarksDepth 0' }, 'near' }, { 'low', { 'ren_HitMarksDepth 0.5' }, 'low' },
    { 'far', {}, 'far' }, { 'play', {}, 'play' },
    { 'off', { 'ren_HitMarks 0' }, 'play' },
    { 'stand', { 'ren_HitMarks 1', 'ren_HitMarksGrass 0' }, 'close' }, { 'clear', { 'ren_HitMarksGrass 1' }, 'close' },
    { 'end', {}, 'play' },
}
