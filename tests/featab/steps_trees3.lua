-- Pine clusters on SCMP_009: the foliage fixes for ambient occlusion (GTAO thin occluders ren_AOThin, rough-depth damping
-- ren_AoFoliage, the sun's share ren_AoSunShare) against the old behaviour, from above and low.
AB_PRESETS = {
    top = { 55, 1.0, 0, 0, 0 },
    low = { 30, 0.45, 30, 0, 10 },
}
BASE = { 'ren_ModernLighting 1', 'ren_Hdr 1', 'ren_HdrCurve 1', 'ren_Grade 2', 'ren_Atmosphere 1', 'ren_HdrAutoExposure 0',
    'ren_ShadowFilter 3', 'ren_CloudShadows 0', 'ren_AmbientOcclusion 4', 'ren_RayAo 0' }
OLD = { 'ren_AOThin 0', 'ren_AoFoliage 0', 'ren_AoSunShare 0' }
NEW = { 'ren_AOThin 1', 'ren_AoFoliage 0.6', 'ren_AoSunShare 0.75' }
AB_STEPS = {
    { 'warm', BASE, 'top' },
    { 'off', { 'ren_AmbientOcclusion 0' }, 'top' },
    { 'high_old', { 'ren_AmbientOcclusion 4', 'ren_AOThin 0', 'ren_AoFoliage 0', 'ren_AoSunShare 0' }, 'top' },
    { 'high_thin', { 'ren_AOThin 1' }, 'top' },
    { 'high_thin3', { 'ren_AOThin 3' }, 'top' },
    { 'high_new', NEW, 'top' },
    { 'high_fol1', { 'ren_AoFoliage 1' }, 'top' },
    { 'high_default', { 'ren_AOThin 2', 'ren_AoFoliage 0.75', 'ren_AoSunShare 0.75' }, 'top' },
    { 'ray_old', { 'ren_AoFoliage 0', 'ren_AoSunShare 0', 'ren_AmbientOcclusion 1', 'ren_RayAo 1' }, 'top' },
    { 'ray_new', { 'ren_AoFoliage 0.6', 'ren_AoSunShare 0.75' }, 'top' },
    { 'low_off', { 'ren_AmbientOcclusion 0', 'ren_RayAo 0' }, 'low' },
    { 'low_old', { 'ren_AmbientOcclusion 4', 'ren_AOThin 0', 'ren_AoFoliage 0', 'ren_AoSunShare 0' }, 'low' },
    { 'low_new', NEW, 'low' },
}
