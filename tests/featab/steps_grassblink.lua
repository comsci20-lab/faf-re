-- Grass blinking with a still camera: the game paused, no wind, frames every quarter second; TAA on, then off, then
-- on again, at the close view and the play view.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Grade 1',
    'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_Hdr 1', 'ren_HdrCurve 2', 'ren_ModernLighting 1',
    'ren_TerrainTessellation 1', 'ren_Grass 1', 'ren_GrassWind 0', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_SkySim 0', 'ren_HdrAutoExposure 0',
}
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    play = { 40, 0.9, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'close' },
    { 'taa_close', {}, 'close' },
    { 'notaa_close', { 'ren_Taa 0' }, 'close' },
    { 'taa_play', { 'ren_Taa 1' }, 'play' },
    { 'notaa_play', { 'ren_Taa 0' }, 'play' },
}
