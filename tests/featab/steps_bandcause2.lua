-- SH.2: which feature draws the far-hill rectangle (map sun, horizon view): each step turns one off, then back on.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 0', 'ren_SunTestElevation 0',
    'ren_ShadowFilterGroundSlope 0',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'base', {}, 'horizon' },
    { 'hills0', { 'ren_ShadowHills 0' }, 'horizon' },
    { 'shadows0', { 'ren_ShadowHills 1', 'ren_Shadows 0' }, 'horizon' },
    { 'dyn0', { 'ren_Shadows 1', 'ren_DynLights 0' }, 'horizon' },
    { 'ao0', { 'ren_DynLights 3', 'ren_AmbientOcclusion 0' }, 'horizon' },
    { 'modern0', { 'ren_AmbientOcclusion 4', 'ren_ModernLighting 0' }, 'horizon' },
    { 'stable0', { 'ren_ModernLighting 1', 'ren_ShadowStable 0' }, 'horizon' },
    { 'margin4', { 'ren_ShadowStable -1', 'ren_ShadowFilterTerrainBias 4' }, 'horizon' },
    { 'atmo0', { 'ren_ShadowFilterTerrainBias 1', 'ren_Atmosphere 0' }, 'horizon' },
    { 'base2', { 'ren_Atmosphere 1' }, 'horizon' },
}
