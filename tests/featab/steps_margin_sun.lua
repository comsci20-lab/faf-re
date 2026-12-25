-- The 4-unit terrain shadow margin under low suns: margin 1 against 4 with the test sun at 17, 10 and 5 degrees, at
-- the hills view (hill shadows) and close up (a unit's shadow and foot).
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 0',
}
AB_PRESETS = {
    hills = { 120, 0.6, 200, 0, 0 },
    close = { 28, 0.9, 40, 0, 0 },
}
AB_STEPS = { { 'warm', LOOK, 'hills' } }
for _, e in ipairs({ 17, 10, 5 }) do
    for _, b in ipairs({ 1, 4 }) do
        table.insert(AB_STEPS, { 'b' .. b .. '_s' .. e .. '_hills', { 'ren_SunTestElevation ' .. e, 'ren_ShadowFilterTerrainBias ' .. b }, 'hills' })
        table.insert(AB_STEPS, { 'b' .. b .. '_s' .. e .. '_close', {}, 'close' })
    end
end
