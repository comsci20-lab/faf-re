-- Which pass makes the everything-on look dark: the play and low views of steps_look_vsref.lua with everything on, then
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
    { 'nomodern_play', with({ 'ren_ModernLighting 0' }), 'play' },
    { 'nomodern_low', {}, 'low' },
    { 'nohdr_play', with({ 'ren_Hdr 0' }), 'play' },
    { 'nohdr_low', {}, 'low' },
    { 'nograde_play', with({ 'ren_Grade 0' }), 'play' },
    { 'nograde_low', {}, 'low' },
    { 'noatmo_play', with({ 'ren_Atmosphere 0' }), 'play' },
    { 'noatmo_low', {}, 'low' },
    { 'noao_play', with({ 'ren_AmbientOcclusion 1', 'ren_RayAo 0', 'ren_RayBounce 0', 'ren_CloudShadows 0' }), 'play' },
    { 'noao_low', {}, 'low' },
    { 'classic_play', with({ 'ren_ModernLighting 0', 'ren_Hdr 0', 'ren_Grade 0', 'ren_Atmosphere 0', 'ren_AmbientOcclusion 1', 'ren_RayAo 0', 'ren_RayBounce 0', 'ren_CloudShadows 0' }), 'play' },
    { 'classic_low', {}, 'low' },
}
