-- ren_ParticleBatch 1 (gathered: one draw per bucket) against 0 (each pooled buffer drawn as it is) in the battle's
-- mid view, alternating.
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1', 'ren_ParticleBatch 1' }, 'mid' },
    { 'batch_a', {}, 'mid' },
    { 'plain_a', { 'ren_ParticleBatch 0' }, 'mid' },
    { 'batch_b', { 'ren_ParticleBatch 1' }, 'mid' },
    { 'plain_b', { 'ren_ParticleBatch 0' }, 'mid' },
    { 'batch_c', { 'ren_ParticleBatch 1' }, 'mid' },
}
