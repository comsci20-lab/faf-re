-- Units and a factory that stand on craters (the end of the 'shelling' scene): the marks stay on the ground under them.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = { near = { 30, 1.0, 0, 0, 0 }, mid = { 70, 1.2, 0, 0, 0 }, far = { 150, 1.3, 0, 0, 0 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_HitMarks 1' }, 'mid' },
    { 'firing', {}, 'mid' }, { 'firing2', {}, 'mid' }, { 'firing3', {}, 'mid' }, { 'firing4', {}, 'mid' },
    { 'firing5', {}, 'mid' }, { 'firing6', {}, 'mid' }, { 'quiet', {}, 'mid' }, { 'quiet2', {}, 'mid' },
    { 'near', {}, 'near' }, { 'near_off', { 'ren_HitMarks 0' }, 'near' },
    { 'mid_off', {}, 'mid' }, { 'mid', { 'ren_HitMarks 1' }, 'mid' },
    { 'far', {}, 'far' }, { 'far_off', { 'ren_HitMarks 0' }, 'far' },
}
