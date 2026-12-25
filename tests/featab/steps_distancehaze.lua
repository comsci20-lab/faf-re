-- The distance haze (ren_AtmosphereHaze) off, at its default and doubled, with the computed sky on (its horizon colours
-- the haze), from a low view, the horizon and the play view; then the default without the computed sky.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_GradeColour 0.85', 'ren_GradeContrast 0.15', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1',
    'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1', 'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1',
    'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_HdrAutoExposure 1', 'ren_HdrBloom 0.4', 'ren_Grass 1',
    'ren_AtmosphereHaze 0',
}
AB_PRESETS = {
    low = { 22, 0.22, 200, -15, 10 },
    horizon = { 70, 0.12, 160, 0, 0 },
    play = { 70, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'off_horizon', {}, 'horizon' },
    { 'off_low', {}, 'low' },
    { 'off_play', {}, 'play' },
    { 'on_play', { 'ren_AtmosphereHaze 0.0015' }, 'play' },
    { 'on_low', {}, 'low' },
    { 'on_horizon', {}, 'horizon' },
    { 'x2_horizon', { 'ren_AtmosphereHaze 0.003' }, 'horizon' },
    { 'x2_low', {}, 'low' },
    { 'nosky_low', { 'ren_AtmosphereHaze 0.0015', 'ren_SkySim 0', 'ren_Clouds 0' }, 'low' },
    { 'nosky_horizon', {}, 'horizon' },
}
