-- Ambient occlusion at High, full against half resolution (ren_AOHalfRes 0 / 1): close and mid views for a look check.
AB_PRESETS = {
    close = { 30, 0.9, 0, 0, 0 },
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_RenderScale 1', 'ren_AOHalfRes 0' }, 'close' },
    { 'close_full', {}, 'close' },
    { 'close_half', { 'ren_AOHalfRes 1' }, 'close' },
    { 'mid_half', {}, 'mid' },
    { 'mid_full', { 'ren_AOHalfRes 0' }, 'mid' },
}
