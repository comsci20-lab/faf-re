-- The large battle held at one view with ground splats keeping their corners (1) and working them out every frame (0).
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1', 'ren_SplatCornersKept 1' }, 'mid' },
    { 'kept_a', {}, 'mid' },
    { 'each_a', { 'ren_SplatCornersKept 0' }, 'mid' },
    { 'kept_b', { 'ren_SplatCornersKept 1' }, 'mid' },
    { 'each_b', { 'ren_SplatCornersKept 0' }, 'mid' },
    { 'kept_c', { 'ren_SplatCornersKept 1' }, 'mid' },
    { 'each_c', { 'ren_SplatCornersKept 0' }, 'mid' },
}
