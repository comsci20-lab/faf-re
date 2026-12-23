-- Modern lighting (ren_ModernLighting) against the classic lighting, with every other graphics addition on, from the
-- views of steps_look_all.lua. Switching rebuilds mesh.fx and terrain.fx, so each arm warms up before its frames.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_WaterSim 1', 'ren_WaterQuality 3', 'ren_WaterSSR 1', 'ren_WaterCaustics 100',
    'ren_WaterDetail 1', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_RayWaterReflections 1', 'ren_RayBounce 1', 'ren_RayAo 1',
}
CLASSIC = { 'ren_ModernLighting 0' }
MODERN = { 'ren_ModernLighting 1' }
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    mid = { 40, 0.65, 35, -10, 0 },
    wide = { 80, 0.9, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'close' },
    { 'classic_close', CLASSIC, 'close' },
    { 'classic_mid', CLASSIC, 'mid' },
    { 'classic_wide', CLASSIC, 'wide' },
    { 'mwarm', MODERN, 'close' },
    { 'modern_close', MODERN, 'close' },
    { 'modern_mid', MODERN, 'mid' },
    { 'modern_wide', MODERN, 'wide' },
    { 'back', CLASSIC, 'close' },
}
