-- Frames dumped every 30 ms with the camera still: do shadows or models blink (user report, 2026-12-22)? Carpet on
-- (as in the m77 window) and off, at the play view, close up and the hills view.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassCarpet 0.7', 'ren_GrassWind 0',
}
AB_PRESETS = {
    play = { 70, 0.95, 0, 0, 0 },
    close = { 28, 0.9, 40, 0, 0 },
    hills = { 120, 0.6, 200, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'play' },
    { 'on_play', {}, 'play' },
    { 'on_close', {}, 'close' },
    { 'on_hills', {}, 'hills' },
    { 'off_hills', { 'ren_GrassCarpet 0' }, 'hills' },
    { 'off_close', {}, 'close' },
}
