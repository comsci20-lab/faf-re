-- SH.2: the ground's slope offset (ren_ShadowFilterGroundSlope, texels) at 0, 1, 2, 4: the far-hill band at the map's
-- sun, the 17-degree meadow shadows that must stay, and a unit's foot close up.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 0',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
    hills = { 120, 0.6, 200, 0, 0 },
    close = { 28, 0.9, 40, 0, 0 },
}
AB_STEPS = { { 'warm', LOOK, 'horizon' } }
for _, g in ipairs({ 0, 1, 2, 4 }) do
    table.insert(AB_STEPS, { 'g' .. g .. '_map_horizon', { 'ren_SunTestElevation 0', 'ren_ShadowFilterGroundSlope ' .. g }, 'horizon' })
    table.insert(AB_STEPS, { 'g' .. g .. '_s17_hills', { 'ren_SunTestElevation 17' }, 'hills' })
    table.insert(AB_STEPS, { 'g' .. g .. '_s17_close', {}, 'close' })
end
