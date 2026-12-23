-- S8.9: the slowest 1 % of frames with no settings changing after the warm-up: only the camera moves between views
-- (near, play, strategic, horizon), each held, so every spike over 16.7 ms comes from the view or the game, not a rebuild.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 1',
}
AB_PRESETS = {
    close = { 28, 0.9, 40, 0, 0 },
    play = { 80, 0.85, 0, 0, 0 },
    hills = { 120, 0.6, 200, 0, 0 },
    horizon = { 70, 0.12, 160, 0, 0 },
    strategic = { 400, 1.4, 0, 0, 0 },
    pan1 = { 80, 0.85, 0, 120, 0 },
    pan2 = { 80, 0.85, 0, 120, 120 },
    pan3 = { 80, 0.85, 0, -120, 60 },
}
AB_STEPS = {
    { 'warm', LOOK, 'play' },
    { 'settle', {}, 'play' },
    { 'close', {}, 'close' },
    { 'play', {}, 'play' },
    { 'pan1', {}, 'pan1' },
    { 'pan2', {}, 'pan2' },
    { 'pan3', {}, 'pan3' },
    { 'hills', {}, 'hills' },
    { 'horizon', {}, 'horizon' },
    { 'strategic', {}, 'strategic' },
    { 'play2', {}, 'play' },
    { 'close2', {}, 'close' },
}
