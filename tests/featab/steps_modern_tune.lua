-- Modern lighting strengths swept at one view (mid), every other graphics addition on (as steps_modern.lua).
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_WaterSim 1', 'ren_WaterQuality 3', 'ren_WaterSSR 1', 'ren_WaterCaustics 100',
    'ren_WaterDetail 1', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 1', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_RayWaterReflections 1', 'ren_RayBounce 1', 'ren_RayAo 1',
}
AB_PRESETS = {
    mid = { 40, 0.65, 35, -10, 0 },
    wide = { 80, 0.9, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'mid' },
    { 'classic_mid', { 'ren_ModernLighting 0' }, 'mid' },
    { 'classic_wide', {}, 'wide' },
    { 'mwarm', { 'ren_ModernLighting 1' }, 'mid' },
    { 'e055_mid', { 'ren_ModernExposure 0.55' }, 'mid' },
    { 'e070_mid', { 'ren_ModernExposure 0.7' }, 'mid' },
    { 'e085_mid', { 'ren_ModernExposure 0.85' }, 'mid' },
    { 'e085_wide', {}, 'wide' },
    { 'e110_mid', { 'ren_ModernExposure 1.1' }, 'mid' },
    { 'e110_wide', {}, 'wide' },
    { 'sky15_mid', { 'ren_ModernExposure 0.85', 'ren_ModernSky 1.5' }, 'mid' },
    { 'sun18_mid', { 'ren_ModernSky 1.1', 'ren_ModernSun 1.8' }, 'mid' },
    { 'amb1_mid', { 'ren_ModernSun 1.4', 'ren_ModernAmbient 1.0' }, 'mid' },
    { 'curve2_mid', { 'ren_ModernAmbient 0.5', 'ren_HdrCurve 2' }, 'mid' },
    { 'nohdr_mid', { 'ren_HdrCurve 1', 'ren_Hdr 0' }, 'mid' },
}
