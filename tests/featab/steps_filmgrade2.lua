-- The film grade without HDR and with it, against the vibrance grade, from the low and the play view (for the
-- renderers and settings steps_filmgrade.lua didn't cover).
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 1', 'ren_GradeVibrance 0.25', 'ren_GradeContrast 0.15', 'ren_GradeColour 0.85', 'ren_TextureAnisotropy 16',
    'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 0', 'ren_HdrCurve 1', 'ren_ModernLighting 1',
    'ren_CloudShadows 0.6', 'ren_Weather 0', 'ren_HdrAutoExposure 1',
}
AB_PRESETS = {
    low = { 22, 0.22, 200, -15, 10 },
    play = { 60, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'play' },
    { 'ldr_g1_play', {}, 'play' },
    { 'ldr_g1_low', {}, 'low' },
    { 'ldr_film_low', { 'ren_Grade 2' }, 'low' },
    { 'ldr_film_play', {}, 'play' },
    { 'hdr_film_play', { 'ren_Hdr 1' }, 'play' },
    { 'hdr_film_low', {}, 'low' },
    { 'hdr_g1_low', { 'ren_Grade 1' }, 'low' },
    { 'hdr_g1_play', {}, 'play' },
}
