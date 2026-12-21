-- The look as the Balanced preset sets it, from four views (featab_camera.lua runs AB_STEPS; see steps_look_all.lua).
LOOK = {
    'ren_AmbientOcclusion 0', 'ren_WaterSim 0', 'ren_WaterQuality 1', 'ren_WaterSSR 0', 'ren_WaterCaustics 0',
    'ren_WaterDetail 0', 'ren_ShadowCascades 0', 'ren_ShadowFilter 1', 'ren_Fxaa 1', 'ren_Sharpen 0.25', 'ren_Grade 0',
    'ren_TextureAnisotropy 4', 'ren_Taa 0', 'ren_Atmosphere 0', 'ren_BloomWide 0', 'ren_DynLights 0', 'ren_Hdr 0',
    'ren_RayWaterReflections 0', 'ren_RayBounce 0', 'ren_RayAo 0',
}
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    mid = { 40, 0.65, 35, -10, 0 },
    low = { 22, 0.22, 200, -15, 10 },
    wide = { 80, 0.9, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'close' },
    { 'close', LOOK, 'close' },
    { 'mid', LOOK, 'mid' },
    { 'low', LOOK, 'low' },
    { 'wide', LOOK, 'wide' },
}
