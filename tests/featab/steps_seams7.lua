-- The hill band fix (terrain margin by texel size): the band views, and play and close views where real hill and unit
-- shadows must stay.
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
    play = { 70, 0.95, 0, 0, 0 },
    close = { 30, 0.9, 40, 0, 0 },
    hills = { 120, 0.6, 200, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'all_horizon', {}, 'horizon' },
    { 'all_lower', {}, 'lower' },
    { 'all_higher', {}, 'higher' },
    { 'all_play', {}, 'play' },
    { 'all_close', {}, 'close' },
    { 'all_hills', {}, 'hills' },
}
