-- Range rings of ten tanks (the rings scene, everything selected) over grass, units and buildings, by both ways of drawing them.
AB_PRESETS = { mid = { 60, 1.1, 0, 0, 0 }, low = { 26, 0.7, 0, 0, 14 } }
AB_STEPS = {
    { 'warm', { 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_HdrAutoExposure 0' }, 'mid' },
    { 'volumes', { 'ren_RangeOnePass 0' }, 'mid' },
    { 'auto', { 'ren_RangeOnePass -1' }, 'mid' },
    { 'auto_early', { 'ren_GroundInterface 0' }, 'mid' },
    { 'low_auto', { 'ren_GroundInterface 1' }, 'low' },
    { 'low_volumes', { 'ren_RangeOnePass 0' }, 'low' },
}
