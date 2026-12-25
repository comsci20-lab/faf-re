-- The film grade (ren_Grade 2) against the vibrance grade (1), with the High preset's film curve (ren_HdrCurve 1):
-- colour 1, 0.85 and 0.7, from close on units (team colours), the low view and the play view.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_WaterSim 1', 'ren_WaterQuality 3', 'ren_WaterSSR 1', 'ren_WaterCaustics 100',
    'ren_WaterDetail 1', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 1', 'ren_GradeVibrance 0.25', 'ren_GradeContrast 0.15', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1',
    'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1', 'ren_HdrCurve 1', 'ren_RayWaterReflections 1', 'ren_RayBounce 1',
    'ren_RayAo 1', 'ren_ModernLighting 1', 'ren_TerrainTessellation 1', 'ren_Grass 1', 'ren_CloudShadows 0.6',
    'ren_Weather 0', 'ren_HdrAutoExposure 1', 'ren_HdrBloom 0.4',
}
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    low = { 22, 0.22, 200, -15, 10 },
    play = { 60, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'close' },
    { 'g1_close', {}, 'close' },
    { 'g1_low', {}, 'low' },
    { 'g1_play', {}, 'play' },
    { 'f100_play', { 'ren_Grade 2', 'ren_GradeColour 1' }, 'play' },
    { 'f100_low', {}, 'low' },
    { 'f85_low', { 'ren_GradeColour 0.85' }, 'low' },
    { 'f85_play', {}, 'play' },
    { 'f85_close', {}, 'close' },
    { 'f70_close', { 'ren_GradeColour 0.7' }, 'close' },
    { 'f70_play', {}, 'play' },
    { 'f70_low', {}, 'low' },
}
