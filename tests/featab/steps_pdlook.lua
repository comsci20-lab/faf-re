-- Look check for ren_ParticleDiscard 1/255 in the battle: off / on / off again, mid and close views.
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
    close = { 40, 0.9, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_RenderScale 1', 'ren_ParticleDiscard 0' }, 'mid' },
    { 'mid_off', {}, 'mid' },
    { 'mid_on', { 'ren_ParticleDiscard 0.0039' }, 'mid' },
    { 'mid_off2', { 'ren_ParticleDiscard 0' }, 'mid' },
    { 'close_off', {}, 'close' },
    { 'close_on', { 'ren_ParticleDiscard 0.0039' }, 'close' },
    { 'close_off2', { 'ren_ParticleDiscard 0' }, 'close' },
}
