-- Range rings of the 'rings' scene from where they show, partly show and don't: the passes around them are left out only
-- where no ring's line crosses the ground in view, and every ring that shows stays.
AB_PRESETS = {
    wide = { 90, 1.2, 0, 0, 0 }, mid = { 45, 1.1, 0, 0, 0 }, edge = { 14, 1.0, 0, 20, 0 }, inside = { 7, 1.2, 0, 0, 0 },
    away = { 40, 1.1, 0, 140, 60 }, low = { 22, 0.35, 0, -4, 4 },
}
AB_STEPS = {
    { 'warm', { 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_HdrAutoExposure 0' }, 'mid' },
    { 'mid', {}, 'mid' }, { 'wide', {}, 'wide' }, { 'edge', {}, 'edge' }, { 'inside', {}, 'inside' },
    { 'low', {}, 'low' }, { 'away', {}, 'away' }, { 'mid_volumes', { 'ren_RangeOnePass 0' }, 'mid' },
    { 'edge_volumes', {}, 'edge' },
}
