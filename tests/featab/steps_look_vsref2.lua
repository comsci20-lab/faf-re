-- (2) with automatic exposure and the HDR bloom on.
-- Our look with every graphics addition on, from views like the FA-Remaster showcase's (close on units, a low view
-- across the land, the horizon, the usual play view), for a side-by-side with its pictures.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_WaterSim 1', 'ren_WaterQuality 3', 'ren_WaterSSR 1', 'ren_WaterCaustics 100',
    'ren_WaterDetail 1', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 1', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 2', 'ren_RayWaterReflections 1', 'ren_RayBounce 1', 'ren_RayAo 1', 'ren_ModernLighting 1',
    'ren_TerrainTessellation 1', 'ren_Grass 1', 'ren_CloudShadows 0.6', 'ren_Weather 0', 'ren_HdrAutoExposure 1', 'ren_HdrBloom 0.4',
}
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    low = { 22, 0.22, 200, -15, 10 },
    horizon = { 70, 0.12, 160, 0, 0 },
    play = { 60, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'close' },
    { 'close', LOOK, 'close' },
    { 'low', LOOK, 'low' },
    { 'horizon', LOOK, 'horizon' },
    { 'play', LOOK, 'play' },
}
