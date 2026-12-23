-- Ambient occlusion at High, full against half resolution (ren_AOHalfRes 0 / 1), alternating in the mid view, with the
-- AO sub-step scopes (AoSearch, AoBlur, AoLast, AoKernel, AoComposite) in the profile.
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1', 'ren_AOHalfRes 0' }, 'mid' },
    { 'full_a', {}, 'mid' },
    { 'half_a', { 'ren_AOHalfRes 1' }, 'mid' },
    { 'full_b', { 'ren_AOHalfRes 0' }, 'mid' },
    { 'half_b', { 'ren_AOHalfRes 1' }, 'mid' },
    { 'full_c', { 'ren_AOHalfRes 0' }, 'mid' },
}
