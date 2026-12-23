-- Faint particle texels discarded (ren_ParticleDiscard) in the battle's mid view at 1080p: 1/255, 0.02 and 0.05
-- against off, alternating so heat and the battle's moment even out.
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1', 'ren_ParticleDiscard 0' }, 'mid' },
    { 'base_a', {}, 'mid' },
    { 'd004', { 'ren_ParticleDiscard 0.004' }, 'mid' },
    { 'base_b', { 'ren_ParticleDiscard 0' }, 'mid' },
    { 'd02', { 'ren_ParticleDiscard 0.02' }, 'mid' },
    { 'base_c', { 'ren_ParticleDiscard 0' }, 'mid' },
    { 'd05', { 'ren_ParticleDiscard 0.05' }, 'mid' },
    { 'base_d', { 'ren_ParticleDiscard 0' }, 'mid' },
}
