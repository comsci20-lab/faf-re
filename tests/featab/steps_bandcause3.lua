-- SH.2: does the far-hill rectangle follow the shadowed volume's far edge (ren_ShadowCoeff x zoom), with and without the stable fit?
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
    { 's1_c25', { 'ren_ShadowStable -1', 'ren_ShadowCoeff 2.5' }, 'horizon' },
    { 's1_c28', { 'ren_ShadowStable -1', 'ren_ShadowCoeff 2.8' }, 'horizon' },
    { 's1_c3', { 'ren_ShadowStable -1', 'ren_ShadowCoeff 3' }, 'horizon' },
    { 's1_c33', { 'ren_ShadowStable -1', 'ren_ShadowCoeff 3.3' }, 'horizon' },
    { 's1_c37', { 'ren_ShadowStable -1', 'ren_ShadowCoeff 3.7' }, 'horizon' },
    { 's1_c45', { 'ren_ShadowStable -1', 'ren_ShadowCoeff 4.5' }, 'horizon' },
    { 's0_c25', { 'ren_ShadowStable 0', 'ren_ShadowCoeff 2.5' }, 'horizon' },
    { 's0_c28', { 'ren_ShadowStable 0', 'ren_ShadowCoeff 2.8' }, 'horizon' },
    { 's0_c3', { 'ren_ShadowStable 0', 'ren_ShadowCoeff 3' }, 'horizon' },
    { 's0_c33', { 'ren_ShadowStable 0', 'ren_ShadowCoeff 3.3' }, 'horizon' },
    { 's0_c37', { 'ren_ShadowStable 0', 'ren_ShadowCoeff 3.7' }, 'horizon' },
    { 's0_c45', { 'ren_ShadowStable 0', 'ren_ShadowCoeff 4.5' }, 'horizon' },
    { 'reset', { 'ren_ShadowStable -1', 'ren_ShadowCoeff 3' }, 'horizon' },
}
