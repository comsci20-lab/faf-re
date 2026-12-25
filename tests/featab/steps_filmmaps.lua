-- The vibrance grade (1) against the film grade (2) on any map, with the High look's film HDR curve: a low view, the
-- play view and strategic zoom (where the map's black edge shows), each held long enough for GPU profile windows.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 1', 'ren_GradeVibrance 0.25', 'ren_GradeContrast 0.15', 'ren_GradeColour 0.85', 'ren_TextureAnisotropy 16',
    'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1', 'ren_HdrCurve 1', 'ren_ModernLighting 1',
    'ren_CloudShadows 0', 'ren_Weather 0', 'ren_HdrAutoExposure 1', 'ren_HdrBloom 0.4', 'ren_Grass 1', 'ren_MaxFps 1000',
}
AB_PRESETS = {
    low = { 22, 0.22, 200, 0, 0 },
    play = { 70, 0.95, 0, 0, 0 },
    strategic = { 700, 1.45, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'play' },
    { 'g1_play', {}, 'play' },
    { 'g1_low', {}, 'low' },
    { 'g1_strategic', {}, 'strategic' },
    { 'film_strategic', { 'ren_Grade 2' }, 'strategic' },
    { 'film_low', {}, 'low' },
    { 'film_play', {}, 'play' },
}
