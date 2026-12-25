-- (2) higher caps: Automatic exposure (ren_HdrAutoExposure): the everything-on look from the play, low, close and horizon views with it
-- off, then on at three keys. Cloud shadows on, so a cloud over the view shows how far it brings the frame back.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_WaterSim 1', 'ren_WaterQuality 3', 'ren_WaterSSR 1', 'ren_WaterCaustics 100',
    'ren_WaterDetail 1', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 1', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 2', 'ren_RayWaterReflections 1', 'ren_RayBounce 1', 'ren_RayAo 1', 'ren_ModernLighting 1',
    'ren_TerrainTessellation 1', 'ren_Grass 1', 'ren_CloudShadows 0.6', 'ren_Weather 0', 'ren_HdrAutoExposure 0',
}
local function with(extra)
    local t = {}
    for _, v in ipairs(LOOK) do table.insert(t, v) end
    for _, v in ipairs(extra) do table.insert(t, v) end
    return t
end
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    low = { 22, 0.22, 200, -15, 10 },
    horizon = { 70, 0.12, 160, 0, 0 },
    play = { 60, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'play' },
    { 'm4k10_play', with({ 'ren_HdrAutoExposure 1', 'ren_HdrAutoMax 4', 'ren_HdrAutoKey 0.1' }), 'play' },
    { 'm4k10_low', {}, 'low' },
    { 'm4k10_close', {}, 'close' },
    { 'm4k10_horizon', {}, 'horizon' },
    { 'm6k10_play', with({ 'ren_HdrAutoExposure 1', 'ren_HdrAutoMax 6', 'ren_HdrAutoKey 0.1' }), 'play' },
    { 'm6k10_low', {}, 'low' },
    { 'm6k10_close', {}, 'close' },
    { 'm6k10_horizon', {}, 'horizon' },
    { 'm6k14_play', with({ 'ren_HdrAutoExposure 1', 'ren_HdrAutoMax 6', 'ren_HdrAutoKey 0.14' }), 'play' },
    { 'm6k14_low', {}, 'low' },
    { 'm6k14_close', {}, 'close' },
    { 'm6k14_horizon', {}, 'horizon' },
    { 'm6k07_play', with({ 'ren_HdrAutoExposure 1', 'ren_HdrAutoMax 6', 'ren_HdrAutoKey 0.07' }), 'play' },
    { 'm6k07_low', {}, 'low' },
    { 'm6k07_close', {}, 'close' },
    { 'm6k07_horizon', {}, 'horizon' },
}
