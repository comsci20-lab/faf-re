-- Which pass adds the saturation: everything on (as steps_look_vsref2), then the grade off, the grade taking colour
-- away, the film curve, modern lighting off, the atmosphere off and HDR off, each from the low and the play view.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_WaterSim 1', 'ren_WaterQuality 3', 'ren_WaterSSR 1', 'ren_WaterCaustics 100',
    'ren_WaterDetail 1', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 1', 'ren_GradeVibrance 0.25', 'ren_GradeContrast 0.15', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1',
    'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1', 'ren_HdrCurve 2', 'ren_RayWaterReflections 1', 'ren_RayBounce 1',
    'ren_RayAo 1', 'ren_ModernLighting 1', 'ren_TerrainTessellation 1', 'ren_Grass 1', 'ren_CloudShadows 0.6',
    'ren_Weather 0', 'ren_HdrAutoExposure 1', 'ren_HdrBloom 0.4',
}
AB_PRESETS = {
    low = { 22, 0.22, 200, -15, 10 },
    play = { 60, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'low' },
    { 'all_low', {}, 'low' },
    { 'all_play', {}, 'play' },
    { 'grade0_play', { 'ren_Grade 0' }, 'play' },
    { 'grade0_low', {}, 'low' },
    { 'vibneg_low', { 'ren_Grade 1', 'ren_GradeVibrance -0.3' }, 'low' },
    { 'vibneg_play', {}, 'play' },
    { 'film_play', { 'ren_GradeVibrance 0.25', 'ren_HdrCurve 1' }, 'play' },
    { 'film_low', {}, 'low' },
    { 'ml0_low', { 'ren_HdrCurve 2', 'ren_ModernLighting 0' }, 'low' },
    { 'ml0_play', {}, 'play' },
    { 'atmo0_play', { 'ren_ModernLighting 1', 'ren_Atmosphere 0' }, 'play' },
    { 'atmo0_low', {}, 'low' },
    { 'hdr0_low', { 'ren_Atmosphere 1', 'ren_Hdr 0' }, 'low' },
    { 'hdr0_play', {}, 'play' },
    { 'clouds0_play', { 'ren_Hdr 1', 'ren_CloudShadows 0' }, 'play' },
    { 'clouds0_low', {}, 'low' },
}
