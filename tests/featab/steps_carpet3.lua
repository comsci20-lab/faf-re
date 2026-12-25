-- Grass carpet off and on at the hills view and strategic zoom, with snow falling and settled (ren_Weather 2), and the
-- debug colour; run on a grass map, a snow map and a desert map.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 0',
}
AB_PRESETS = {
    hills = { 120, 0.6, 200, 0, 0 },
    strategic = { 400, 1.3, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'hills' },
    { 'off_hills', { 'ren_GrassCarpet 0' }, 'hills' },
    { 'on_hills', { 'ren_GrassCarpet 0.7' }, 'hills' },
    { 'on_strategic', {}, 'strategic' },
    { 'off_strategic', { 'ren_GrassCarpet 0' }, 'strategic' },
    { 'debug_hills', { 'ren_GrassCarpet 0.7', 'ren_GrassDebug 1' }, 'hills' },
    { 'snow_off_hills', { 'ren_GrassDebug 0', 'ren_Weather 2', 'ren_GrassCarpet 0' }, 'hills' },
    { 'snow_on_hills', { 'ren_GrassCarpet 0.7' }, 'hills' },
    { 'snow_debug_hills', { 'ren_GrassDebug 1' }, 'hills' },
}
