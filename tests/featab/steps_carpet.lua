-- Grass carpet (ren_GrassCarpet): off, the default 0.7 and 1 at the hills view (zoom 120), the play view, strategic
-- zoom and close up; then the carpet's own debug colour to see where it lies.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassCarpet 0',
}
AB_PRESETS = {
    hills = { 120, 0.6, 200, 0, 0 },
    play = { 70, 0.95, 0, 0, 0 },
    strategic = { 400, 1.3, 0, 0, 0 },
    close = { 28, 0.9, 40, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'hills' },
    { 'off_hills', {}, 'hills' },
    { 'off_play', {}, 'play' },
    { 'off_strategic', {}, 'strategic' },
    { 'off_close', {}, 'close' },
    { 'c7_close', { 'ren_GrassCarpet 0.7' }, 'close' },
    { 'c7_strategic', {}, 'strategic' },
    { 'c7_play', {}, 'play' },
    { 'c7_hills', {}, 'hills' },
    { 'c10_hills', { 'ren_GrassCarpet 1' }, 'hills' },
    { 'c10_strategic', {}, 'strategic' },
    { 'debug_hills', { 'ren_GrassDebug 1' }, 'hills' },
}
