-- (2) Which part of the occlusion group: which pass makes the everything-on look dark: the play and low views of steps_look_vsref.lua with everything on, then
-- one suspect off at a time (modern lighting, HDR, grade, atmosphere, occlusion and bounce), then all of them off.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_WaterSim 1', 'ren_WaterQuality 3', 'ren_WaterSSR 1', 'ren_WaterCaustics 100',
    'ren_WaterDetail 1', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 1', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 2', 'ren_RayWaterReflections 1', 'ren_RayBounce 1', 'ren_RayAo 1', 'ren_ModernLighting 1',
    'ren_TerrainTessellation 1', 'ren_Grass 1', 'ren_CloudShadows 0.6', 'ren_Weather 0',
}
local function with(extra)
    local t = {}
    for _, v in ipairs(LOOK) do table.insert(t, v) end
    for _, v in ipairs(extra) do table.insert(t, v) end
    return t
end
AB_PRESETS = {
    low = { 22, 0.22, 200, -15, 10 },
    play = { 60, 0.95, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'play' },
    { 'all_play', LOOK, 'play' },
    { 'all_low', LOOK, 'low' },
    { 'gtaooff_play', with({ 'ren_AmbientOcclusion 1' }), 'play' },
    { 'gtaooff_low', {}, 'low' },
    { 'rayaooff_play', with({ 'ren_RayAo 0' }), 'play' },
    { 'rayaooff_low', {}, 'low' },
    { 'bounceoff_play', with({ 'ren_RayBounce 0' }), 'play' },
    { 'bounceoff_low', {}, 'low' },
    { 'cloudoff_play', with({ 'ren_CloudShadows 0' }), 'play' },
    { 'cloudoff_low', {}, 'low' },
    { 'aooff_play', with({ 'ren_AmbientOcclusion 0', 'ren_RayAo 0' }), 'play' },
    { 'aooff_low', {}, 'low' },
}
