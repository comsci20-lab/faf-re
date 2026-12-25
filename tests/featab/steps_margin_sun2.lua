-- The terrain shadow margin between 1 and 4: the sun-17 meadow shadows that 4 removes, and the far-hill band at the
-- map's own sun, at 1, 2, 3 and 4.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 0',
}
AB_PRESETS = {
    hills = { 120, 0.6, 200, 0, 0 },
    horizon = { 70, 0.12, 160, 0, 0 },
}
AB_STEPS = { { 'warm', LOOK, 'hills' } }
for _, b in ipairs({ 1, 2, 3, 4 }) do
    table.insert(AB_STEPS, { 'b' .. b .. '_s17_hills', { 'ren_SunTestElevation 17', 'ren_ShadowFilterTerrainBias ' .. b }, 'hills' })
end
for _, b in ipairs({ 1, 2, 3, 4 }) do
    table.insert(AB_STEPS, { 'b' .. b .. '_map_horizon', { 'ren_SunTestElevation 0', 'ren_ShadowFilterTerrainBias ' .. b }, 'horizon' })
end
