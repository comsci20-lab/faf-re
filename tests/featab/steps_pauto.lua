-- ren_ParticleDiscard at its default (auto, -1), forced off (0), and auto again: the battle's mid view.
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1' }, 'mid' },
    { 'auto_a', {}, 'mid' },
    { 'off', { 'ren_ParticleDiscard 0' }, 'mid' },
    { 'auto_b', { 'ren_ParticleDiscard -1' }, 'mid' },
}
