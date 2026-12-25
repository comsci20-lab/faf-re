-- Where the grass pass puts tufts and how much of them shows: the views of steps_look_vsref.lua with every addition on,
-- then the tufts drawn magenta (ren_GrassDebug), then tufts three times as tall.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Grade 1',
    'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_Hdr 1', 'ren_HdrCurve 2', 'ren_ModernLighting 1',
    'ren_TerrainTessellation 1', 'ren_Grass 1', 'ren_CloudShadows 0', 'ren_Weather 0',
}
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    low = { 22, 0.22, 200, -15, 10 },
    play = { 60, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'close' },
    { 'close', LOOK, 'close' },
    { 'low', {}, 'low' },
    { 'play', {}, 'play' },
    { 'dbg_close', { 'ren_GrassDebug 1' }, 'close' },
    { 'dbg_low', {}, 'low' },
    { 'dbg_play', {}, 'play' },
    { 'tall_close', { 'ren_GrassDebug 0', 'ren_GrassHeight 0.5' }, 'close' },
    { 'tall_low', {}, 'low' },
    { 'tall_play', {}, 'play' },
}
