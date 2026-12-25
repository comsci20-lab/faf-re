-- The distance haze at its default (0.003) against off, with the computed sky, at strategic zoom (must stay clear),
-- the play view and a horizon view.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_GradeColour 0.85', 'ren_GradeContrast 0.15', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1',
    'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1', 'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1',
    'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_HdrAutoExposure 1', 'ren_HdrBloom 0.4', 'ren_Grass 1',
    'ren_AtmosphereHaze 0',
}
AB_PRESETS = {
    strategic = { 700, 1.45, 0, 0, 0 },
    play = { 70, 0.95, 0, 0, 0 },
    horizon = { 70, 0.12, 160, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'off_horizon', {}, 'horizon' },
    { 'off_play', {}, 'play' },
    { 'off_strategic', {}, 'strategic' },
    { 'on_strategic', { 'ren_AtmosphereHaze 0.003' }, 'strategic' },
    { 'on_play', {}, 'play' },
    { 'on_horizon', {}, 'horizon' },
}
