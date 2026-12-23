-- ren_ParticleDiscard at its default (no command sets it), then off, then the default again: the battle's mid view.
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1' }, 'mid' },
    { 'default_a', {}, 'mid' },
    { 'off', { 'ren_ParticleDiscard 0' }, 'mid' },
    { 'default_b', { 'ren_ParticleDiscard 0.004' }, 'mid' },
}
