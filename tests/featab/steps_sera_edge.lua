-- T8: a light outline along the edge of the building part in front of the Seraphim generator's orb. Close views of the
-- orb with everything on, then one suspect off at a time (ray AO, GTAO, temporal AA, sharpening, bloom, lights).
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
    near = { 40, 0.45, 200, -15, 10 },
}
AB_STEPS = {
    { 'warm', LOOK, 'low' },
    { 'all_low', LOOK, 'low' },
    { 'all_near', {}, 'near' },
    { 'rayao0_low', with({ 'ren_RayAo 0' }), 'low' },
    { 'rayao0_near', {}, 'near' },
    { 'gtao0_low', with({ 'ren_AmbientOcclusion 1' }), 'low' },
    { 'ao0_low', with({ 'ren_AmbientOcclusion 0', 'ren_RayAo 0' }), 'low' },
    { 'taa0_low', with({ 'ren_Taa 0' }), 'low' },
    { 'sharp0_low', with({ 'ren_Sharpen 0' }), 'low' },
    { 'bloom0_low', with({ 'ren_BloomWide 0' }), 'low' },
    { 'bounce0_low', with({ 'ren_RayBounce 0' }), 'low' },
    { 'lights0_low', with({ 'ren_DynLights 0' }), 'low' },
}
