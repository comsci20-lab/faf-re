-- ren_ParticleDiscard (default) against 0 where faint texels pile up most: strategic zoom and mid, with everything that
-- moves while paused turned off: off / on / off again.
AB_PRESETS = {
    strategic = { 700, 1.45, 0, 0, 0 },
    mid = { 90, 1.0, 0, 0, 0 },
}
local still = { 'ren_RenderScale 1', 'ren_Taa 0', 'ren_HdrAutoExposure 0', 'ren_SkySim 0', 'ren_CloudShadows 0', 'ren_ParticleDiscard 0' }
AB_STEPS = {
    { 'warm1', still, 'strategic' },
    { 'strategic_off', {}, 'strategic' },
    { 'strategic_on', { 'ren_ParticleDiscard 0.0039' }, 'strategic' },
    { 'strategic_off2', { 'ren_ParticleDiscard 0' }, 'strategic' },
    { 'mid_off', {}, 'mid' },
    { 'mid_on', { 'ren_ParticleDiscard 0.0039' }, 'mid' },
    { 'mid_off2', { 'ren_ParticleDiscard 0' }, 'mid' },
}
