-- Fix checks: the water seam at strategic zoom with the game paused (straight and moved camera), and the hill band
-- against the shadow distance (a far plane past the hill should remove it if the band is ground past the far plane).
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_WaterSim 1', 'ren_WaterDetail 1',
    'ren_WaterSSR 1', 'ren_WaterCaustics 100', 'ren_WaterQuality 3', 'ren_RayWaterReflections 1',
}
AB_PRESETS = {
    strategic = { 700, 1.45, 0, 0, 0 },
    shifted = { 700, 1.45, 0, 60, 40 },
    horizon = { 70, 0.12, 160, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'all_horizon', {}, 'horizon' },
    { 'all_strategic', {}, 'strategic' },
    { 'all_shifted', {}, 'shifted' },
    { 'swell0_strategic', { 'ren_WaterSwell 0' }, 'strategic' },
    { 'coeff6_horizon', { 'ren_WaterSwell 40', 'ren_ShadowCoeff 6' }, 'horizon' },
    { 'coeff12_horizon', { 'ren_ShadowCoeff 12' }, 'horizon' },
    { 'back_horizon', { 'ren_ShadowCoeff 3' }, 'horizon' },
}
