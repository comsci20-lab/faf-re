-- The large battle with ground splats keeping their corners and each kept one compared with a fresh one
-- (ren_SplatCornersKept 2): the log must hold no "splat corners:" line.
AB_PRESETS = {
    close = { 30, 0.9, 0, 0, 0 },
    mid = { 90, 1.0, 0, 0, 0 },
    strategic = { 700, 1.45, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1', 'ren_SplatCornersKept 2' }, 'mid' },
    { 'mid_a', {}, 'mid' },
    { 'close_a', {}, 'close' },
    { 'strategic_a', {}, 'strategic' },
    { 'mid_b', {}, 'mid' },
    { 'close_b', {}, 'close' },
}
