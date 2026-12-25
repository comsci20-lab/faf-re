-- Grass blinking from a full tuft list: paused, no wind, no TAA, the near camera; the grass reaches further as
-- ren_GrassMinPixels drops (2 the default, 1 as a 4K screen at 2), so more tufts compete for the list.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 0', 'ren_Grade 1',
    'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_Hdr 1', 'ren_HdrCurve 2', 'ren_ModernLighting 1',
    'ren_TerrainTessellation 1', 'ren_Grass 1', 'ren_GrassWind 0', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_SkySim 0', 'ren_HdrAutoExposure 0', 'ren_GrassDebug 0',
}
AB_PRESETS = {
    near = { 9, 0.75, 0, 0, 0 },
    play = { 40, 0.9, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'near' },
    { 'px2_near', {}, 'near' },
    { 'px1_near', { 'ren_GrassMinPixels 1' }, 'near' },
    { 'px05_near', { 'ren_GrassMinPixels 0.5' }, 'near' },
    { 'px05_play', {}, 'play' },
    { 'px2_play', { 'ren_GrassMinPixels 2' }, 'play' },
}
