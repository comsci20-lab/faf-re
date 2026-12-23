-- SH.2: shadows fade out over the last 15% of the shadow distance. The far-hill rectangle at the map's sun across
-- shadow distances, and the 17 and 34 degree suns on the hills and close up, where nothing near may change.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 0', 'ren_SunTestElevation 0',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
    hills = { 120, 0.6, 200, 0, 0 },
    close = { 28, 0.9, 40, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'c25_horizon', { 'ren_ShadowCoeff 2.5' }, 'horizon' },
    { 'c3_horizon', { 'ren_ShadowCoeff 3' }, 'horizon' },
    { 'c35_horizon', { 'ren_ShadowCoeff 3.5' }, 'horizon' },
    { 'map_hills', {}, 'hills' },
    { 's17_hills', { 'ren_SunTestElevation 17' }, 'hills' },
    { 's17_close', {}, 'close' },
    { 's34_hills', { 'ren_SunTestElevation 34' }, 'hills' },
    { 's34_close', {}, 'close' },
    { 's10_horizon', { 'ren_SunTestElevation 10' }, 'horizon' },
}
