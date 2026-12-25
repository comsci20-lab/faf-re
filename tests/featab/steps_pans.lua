-- S8.9: smooth camera moves as played (a sixth preset value glides the camera there over that many seconds): pans at
-- play zoom, a zoom out to the strategic view and back, a turn. No settings change after the warm-up.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 1',
}
AB_PRESETS = {
    play = { 80, 0.85, 0, 0, 0 },
    panE = { 80, 0.85, 0, 120, 0, 3 },
    panNE = { 80, 0.85, 0, 120, 120, 3 },
    panW = { 80, 0.85, 0, -120, 60, 3 },
    home = { 80, 0.85, 0, 0, 0, 3 },
    zoomout = { 400, 1.4, 0, 0, 0, 3 },
    zoomin = { 40, 0.8, 0, 0, 0, 3 },
    turn = { 40, 0.8, 1.6, 0, 0, 3 },
    pansmall = { 40, 0.8, 1.6, 30, 30, 3 },
}
AB_STEPS = {
    { 'warm', LOOK, 'play' },
    { 'settle', {}, 'play' },
    { 'panE', {}, 'panE' },
    { 'panNE', {}, 'panNE' },
    { 'panW', {}, 'panW' },
    { 'home', {}, 'home' },
    { 'zoomout', {}, 'zoomout' },
    { 'zoomin', {}, 'zoomin' },
    { 'turn', {}, 'turn' },
    { 'pansmall', {}, 'pansmall' },
}
