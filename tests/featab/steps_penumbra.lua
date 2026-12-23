-- SH.2b: softer shadows under a low sun. The High level's widest soft edge (ren_ShadowPenumbraMax, 6 texels) and its
-- softening per distance (ren_ShadowPenumbraTan, 0.04) against wider ones, at suns 10 and 17 degrees.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 0',
}
AB_PRESETS = {
    hills = { 120, 0.6, 200, 0, 0 },
    close = { 28, 0.9, 40, 0, 0 },
    low = { 50, 0.35, 120, 0, 0 },
}
AB_STEPS = { { 'warm', LOOK, 'hills' } }
local combos = { { 'm6t4', 0, 0 }, { 'm9t4', 9, 0 }, { 'm12t4', 12, 0 }, { 'm9t6', 9, 0.06 }, { 'm12t8', 12, 0.08 } }
for _, sun in ipairs({ 10, 17 }) do
    for _, c in ipairs(combos) do
        local name = 's' .. sun .. '_' .. c[1]
        table.insert(AB_STEPS, { name .. '_hills', { 'ren_SunTestElevation ' .. sun, 'ren_ShadowPenumbraMax ' .. c[2], 'ren_ShadowPenumbraTan ' .. c[3] }, 'hills' })
        table.insert(AB_STEPS, { name .. '_close', {}, 'close' })
        table.insert(AB_STEPS, { name .. '_low', {}, 'low' })
    end
end
