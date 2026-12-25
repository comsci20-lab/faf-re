-- Grass carpet cost: off and on (0.7) alternated three times at the hills view and at strategic zoom.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassCarpet 0',
}
AB_PRESETS = {
    hills = { 120, 0.6, 200, 0, 0 },
    strategic = { 400, 1.3, 0, 0, 0 },
}
AB_STEPS = { { 'warm', LOOK, 'hills' } }
for i = 1, 3 do
    table.insert(AB_STEPS, { 'off' .. i .. '_hills', { 'ren_GrassCarpet 0' }, 'hills' })
    table.insert(AB_STEPS, { 'on' .. i .. '_hills', { 'ren_GrassCarpet 0.7' }, 'hills' })
    table.insert(AB_STEPS, { 'off' .. i .. '_strategic', { 'ren_GrassCarpet 0' }, 'strategic' })
    table.insert(AB_STEPS, { 'on' .. i .. '_strategic', { 'ren_GrassCarpet 0.7' }, 'strategic' })
end
