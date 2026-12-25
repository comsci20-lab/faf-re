-- Second pass for the hill band (horizon view) and the water seams (strategic zoom): the additions the first pass left
-- on, one off at a time from the High look.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_WaterSim 1', 'ren_WaterDetail 1',
    'ren_WaterSSR 1', 'ren_WaterCaustics 100', 'ren_WaterQuality 3', 'ren_RayWaterReflections 1',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
    strategic = { 700, 1.45, 0, 0, 0 },
}
local cases = {
    { 'ao0', { 'ren_AmbientOcclusion 0' }, { 'ren_AmbientOcclusion 4' } },
    { 'taa0', { 'ren_Taa 0' }, { 'ren_Taa 1' } },
    { 'hdr0', { 'ren_Hdr 0' }, { 'ren_Hdr 1' } },
    { 'grade0', { 'ren_Grade 0' }, { 'ren_Grade 2' } },
    { 'sharp0', { 'ren_Sharpen 0' }, { 'ren_Sharpen 0.5' } },
    { 'dyn0', { 'ren_DynLights 0' }, { 'ren_DynLights 3' } },
    { 'grass0', { 'ren_Grass 0' }, { 'ren_Grass 1' } },
    { 'bloom0', { 'ren_BloomWide 0' }, { 'ren_BloomWide 1' } },
    { 'filter0', { 'ren_ShadowFilter 0' }, { 'ren_ShadowFilter 3' } },
    { 'sky0', { 'ren_SkySim 0', 'ren_Clouds 0' }, { 'ren_SkySim 1', 'ren_Clouds 1' } },
    { 'atmo0', { 'ren_Atmosphere 0' }, { 'ren_Atmosphere 1' } },
    { 'ml0', { 'ren_ModernLighting 0' }, { 'ren_ModernLighting 1' } },
}
AB_STEPS = { { 'warm', LOOK, 'horizon' }, { 'all_horizon', {}, 'horizon' } }
for _, view in ipairs({ 'horizon', 'strategic' }) do
    if view == 'strategic' then
        table.insert(AB_STEPS, { 'all_strategic', {}, 'strategic' })
    end
    for i, c in ipairs(cases) do
        local cmds = {}
        if i > 1 then
            for _, s in ipairs(cases[i - 1][3]) do table.insert(cmds, s) end
        end
        for _, s in ipairs(c[2]) do table.insert(cmds, s) end
        table.insert(AB_STEPS, { c[1] .. '_' .. view, cmds, view })
    end
    table.insert(AB_STEPS, { 'reset_' .. view, cases[table.getn(cases)][3], view })
end
