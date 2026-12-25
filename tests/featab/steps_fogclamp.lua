-- Height fog and sun shafts with the distance haze off and HDR on (the composite's clamp changed from 1 to the HDR
-- range): horizon and play views, to compare builds before and after.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 0',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
    sun = { 70, 0.12, 40, 0, 0 },
    play = { 70, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'fog_horizon', { 'ren_AtmosphereHaze 0' }, 'horizon' },
    { 'fog_sun', {}, 'sun' },
    { 'fog_play', {}, 'play' },
}
