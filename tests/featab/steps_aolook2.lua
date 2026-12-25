-- Ambient occlusion at High, full / half / full again (ren_AOHalfRes 0 / 1 / 0) on a still scene: the two full
-- frames show what changes without the switch.
AB_PRESETS = {
    close = { 30, 0.9, 0, 0, 0 },
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_RenderScale 1', 'ren_AOHalfRes 0' }, 'close' },
    { 'close_full', {}, 'close' },
    { 'close_half', { 'ren_AOHalfRes 1' }, 'close' },
    { 'close_full2', { 'ren_AOHalfRes 0' }, 'close' },
    { 'mid_full', {}, 'mid' },
    { 'mid_half', { 'ren_AOHalfRes 1' }, 'mid' },
    { 'mid_full2', { 'ren_AOHalfRes 0' }, 'mid' },
}
