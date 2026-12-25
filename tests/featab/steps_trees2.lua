-- Pine clusters on SCMP_009: which part of ambient occlusion blackens the trees (GTAO, the compute kernel's contact
-- shadows, ray-traced occlusion), from above and low.
AB_PRESETS = {
    top = { 55, 1.0, 0, 0, 0 },
    low = { 30, 0.45, 30, 0, 10 },
}
BASE = { 'ren_ModernLighting 1', 'ren_Hdr 1', 'ren_HdrCurve 1', 'ren_Grade 2', 'ren_Atmosphere 1', 'ren_HdrAutoExposure 0',
    'ren_ShadowFilter 3', 'ren_CloudShadows 0', 'ren_AoContact 0.35' }
AB_STEPS = {
    { 'warm', BASE, 'top' },
    { 'off', { 'ren_AmbientOcclusion 0', 'ren_RayAo 0' }, 'top' },
    { 'high_ray', { 'ren_AmbientOcclusion 4', 'ren_RayAo 1' }, 'top' },
    { 'high', { 'ren_RayAo 0' }, 'top' },
    { 'high_nocontact', { 'ren_AoContact 0' }, 'top' },
    { 'high_nokernel', { 'ren_AoContact 0.35', 'ren_Ao 0' }, 'top' },
    { 'std', { 'ren_Ao -1', 'ren_AmbientOcclusion 1' }, 'top' },
    { 'std_ray', { 'ren_RayAo 1' }, 'top' },
    { 'medium', { 'ren_RayAo 0', 'ren_AmbientOcclusion 3' }, 'top' },
    { 'low_off', { 'ren_AmbientOcclusion 0' }, 'low' },
    { 'low_high', { 'ren_AmbientOcclusion 4' }, 'low' },
    { 'low_std_ray', { 'ren_AmbientOcclusion 1', 'ren_RayAo 1' }, 'low' },
}
