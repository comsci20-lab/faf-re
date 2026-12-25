-- The moving large battle with ren_ParticleBatch 2: every gathered run is compared at its draw with what the
-- per-buffer draws would send. Then the same with the two-resolution particle path forced on at any window size (as a
-- 4K view has it), against the per-buffer draws. The log must hold no "particle batch: a gathered run" line.
AB_PRESETS = {
    close = { 30, 0.9, 0, 0, 0 },
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1', 'ren_ParticleBatch 2' }, 'mid' },
    { 'check_mid', {}, 'mid' },
    { 'check_close', {}, 'close' },
    { 'low_check_mid', { 'ren_ParticleLowResMinViewport 0', 'ren_ParticleLowResMinMpix 0',
                         'ren_ParticleLowResMinOverdraw 0' }, 'mid' },
    { 'low_each_mid', { 'ren_ParticleBatch 0' }, 'mid' },
    { 'low_check_close', { 'ren_ParticleBatch 2' }, 'close' },
    { 'low_each_close', { 'ren_ParticleBatch 0' }, 'close' },
}
