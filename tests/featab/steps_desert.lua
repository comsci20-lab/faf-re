-- Critic check: pebbles on a map whose layers all read as rock (little_pass_x05), close, low and from the play
-- height, then the same with the grass pass's debug colours (tufts magenta, stones cyan).
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowFilter 3', 'ren_Grade 2', 'ren_Atmosphere 1', 'ren_Hdr 1', 'ren_HdrCurve 1',
    'ren_ModernLighting 1', 'ren_HdrAutoExposure 0', 'ren_Grass 1', 'ren_CloudShadows 0', 'ren_Weather 0',
}
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    low = { 22, 0.22, 200, -15, 10 },
    play = { 60, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'close' },
    { 'close', {}, 'close' },
    { 'low', {}, 'low' },
    { 'play', {}, 'play' },
    { 'dbg_close', { 'ren_GrassDebug 1' }, 'close' },
    { 'dbg_play', {}, 'play' },
}
