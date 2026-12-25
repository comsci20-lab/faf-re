-- Pine clusters on SCMP_009 (about 795, 236): which addition turns the trees and their shadows black. Each step drops one
-- addition from the High look; 'legacy' drops them all.
AB_PRESETS = {
    top = { 55, 1.0, 0, 0, 0 },
    low = { 30, 0.45, 30, 0, 10 },
}
LOOK = { 'ren_AmbientOcclusion 4', 'ren_RayAo 1', 'ren_RayBounce 1', 'ren_ModernLighting 1', 'ren_Hdr 1', 'ren_HdrCurve 1',
    'ren_Grade 2', 'ren_Atmosphere 1', 'ren_HdrAutoExposure 1', 'ren_ShadowFilter 3', 'ren_CloudShadows 0' }
LEGACY = { 'ren_AmbientOcclusion 0', 'ren_RayAo 0', 'ren_RayBounce 0', 'ren_ModernLighting 0', 'ren_Hdr 0', 'ren_HdrCurve 0',
    'ren_Grade 0', 'ren_Atmosphere 0', 'ren_HdrAutoExposure 0', 'ren_ShadowFilter 0' }
AB_STEPS = {
    { 'warm', LOOK, 'top' },
    { 'all_top', LOOK, 'top' },
    { 'noao_top', { 'ren_AmbientOcclusion 0', 'ren_RayAo 0' }, 'top' },
    { 'nomodern_top', { 'ren_AmbientOcclusion 4', 'ren_RayAo 1', 'ren_ModernLighting 0' }, 'top' },
    { 'nohdr_top', { 'ren_ModernLighting 1', 'ren_Hdr 0', 'ren_HdrCurve 0', 'ren_HdrAutoExposure 0' }, 'top' },
    { 'nograde_top', { 'ren_Hdr 1', 'ren_HdrCurve 1', 'ren_HdrAutoExposure 1', 'ren_Grade 0' }, 'top' },
    { 'nobounce_top', { 'ren_Grade 2', 'ren_RayBounce 0' }, 'top' },
    { 'legacy_top', LEGACY, 'top' },
    { 'legacy_low', LEGACY, 'low' },
    { 'all_low', LOOK, 'low' },
    { 'noao_low', { 'ren_AmbientOcclusion 0', 'ren_RayAo 0' }, 'low' },
}
