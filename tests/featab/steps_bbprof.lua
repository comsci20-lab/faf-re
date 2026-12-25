-- A large battle held at one view, uncapped, for sampling where the frame's thread spends its time.
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1' }, 'mid' },
    { 'mid_a', {}, 'mid' },
    { 'mid_b', {}, 'mid' },
    { 'mid_c', {}, 'mid' },
}
