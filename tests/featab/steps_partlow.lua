-- Low-resolution particles on a slow card at 1080p: the battle's mid view with the viewport threshold lifted, at the
-- default size threshold and smaller ones, alternating with the default so heat and the battle's moment even out.
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1' }, 'mid' },
    { 'base_a', {}, 'mid' },
    { 'lr320', { 'ren_ParticleLowResMinViewport 0' }, 'mid' },
    { 'base_b', { 'ren_ParticleLowResMinViewport 5' }, 'mid' },
    { 'lr128', { 'ren_ParticleLowResMinViewport 0', 'ren_ParticleLowResSize 128', 'ren_ParticleLowResMinMpix 20', 'ren_ParticleLowResMinOverdraw 3' }, 'mid' },
    { 'base_c', { 'ren_ParticleLowResMinViewport 5', 'ren_ParticleLowResSize 320', 'ren_ParticleLowResMinMpix 150', 'ren_ParticleLowResMinOverdraw 14' }, 'mid' },
    { 'lr64', { 'ren_ParticleLowResMinViewport 0', 'ren_ParticleLowResSize 64', 'ren_ParticleLowResMinMpix 0', 'ren_ParticleLowResMinOverdraw 0' }, 'mid' },
    { 'base_d', { 'ren_ParticleLowResMinViewport 5', 'ren_ParticleLowResSize 320', 'ren_ParticleLowResMinMpix 150', 'ren_ParticleLowResMinOverdraw 14' }, 'mid' },
}
