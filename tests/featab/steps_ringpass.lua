-- Range rings over grass by both ways of drawing them (ren_RangeOnePass), with ren_GroundInterface on and off.
AB_PRESETS = { mid = { 45, 1.1, 0, 0, 0 }, low = { 22, 0.6, 0, -4, 4 } }
AB_STEPS = {
    { 'warm', { 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_HdrAutoExposure 0' }, 'mid' },
    { 'volumes', { 'ren_RangeOnePass 0', 'ren_GroundInterface 1' }, 'mid' },
    { 'onepass', { 'ren_RangeOnePass 1' }, 'mid' },
    { 'onepass_early', { 'ren_GroundInterface 0' }, 'mid' },
    { 'volumes_early', { 'ren_RangeOnePass 0' }, 'mid' },
    { 'low_volumes', { 'ren_GroundInterface 1' }, 'low' },
    { 'low_onepass', { 'ren_RangeOnePass 1' }, 'low' },
}
