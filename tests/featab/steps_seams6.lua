-- The hill band (horizon view): a filtered-lookup bias problem, or the stable box past the shadow distance.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
    lower = { 50, 0.12, 160, 0, 0 },
    higher = { 110, 0.12, 160, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'all_horizon', {}, 'horizon' },
    { 'slope0_horizon', { 'ren_ShadowFilterSlope 0' }, 'horizon' },
    { 'tbias4_horizon', { 'ren_ShadowFilterSlope 1', 'ren_ShadowFilterTerrainBias 4' }, 'horizon' },
    { 'bias4_horizon', { 'ren_ShadowFilterTerrainBias 1', 'ren_ShadowFilterBias 2' }, 'horizon' },
    { 'filter1_horizon', { 'ren_ShadowFilterBias 0.5', 'ren_ShadowFilter 1' }, 'horizon' },
    { 'all_lower', { 'ren_ShadowFilter 3' }, 'lower' },
    { 'all_higher', {}, 'higher' },
}
