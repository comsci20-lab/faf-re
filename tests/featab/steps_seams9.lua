-- The 4-unit terrain margin at its default: the hill band view, a unit's shadow and foot close up, the hills view.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
    close = { 28, 0.9, 40, 0, 0 },
    hills = { 120, 0.6, 200, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'm4_horizon', {}, 'horizon' },
    { 'm4_close', {}, 'close' },
    { 'm4_hills', {}, 'hills' },
    { 'm1_hills', { 'ren_ShadowFilterTerrainBias 1' }, 'hills' },
    { 'm1_close', {}, 'close' },
    { 'm1_horizon', {}, 'horizon' },
}
