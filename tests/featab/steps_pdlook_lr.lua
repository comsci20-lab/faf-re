-- ren_ParticleDiscard 1/255 with the low-resolution particle path forced at 1080p (every quad of 64 px and up, no
-- cost conditions), so the discard inside the low-resolution twins runs: off / on / off again, mid and close.
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
    close = { 40, 0.9, 0, 0, 0 },
}
local force = { 'ren_RenderScale 1', 'ren_ParticleLowRes 1', 'ren_ParticleLowResMinViewport 0', 'ren_ParticleLowResSize 64',
    'ren_ParticleLowResMinMpix 0', 'ren_ParticleLowResMinOverdraw 0', 'ren_ParticleDiscard 0' }
AB_STEPS = {
    { 'warm1', force, 'mid' },
    { 'mid_off', {}, 'mid' },
    { 'mid_on', { 'ren_ParticleDiscard 0.0039' }, 'mid' },
    { 'mid_off2', { 'ren_ParticleDiscard 0' }, 'mid' },
    { 'close_off', {}, 'close' },
    { 'close_on', { 'ren_ParticleDiscard 0.0039' }, 'close' },
    { 'close_off2', { 'ren_ParticleDiscard 0' }, 'close' },
}
