-- Blinking hunt 2: the Seraphim power generators up close (frames every 30 ms), then a pan in small steps done twice
-- over the same positions; with the game paused and the wind off, any difference between the two passes at one
-- position is something that blinks.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassCarpet 0.7', 'ren_GrassWind 0',
}
AB_PRESETS = {
    gen1 = { 18, 0.8, 30, -30, 6 },
    gen3 = { 22, 0.8, 30, -5, 6 },
}
for i = 0, 7 do
    AB_PRESETS['pan' .. i] = { 45, 0.9, 0, -20 + i * 1.5, 0 }
end
AB_STEPS = {
    { 'warm', LOOK, 'gen1' },
    { 'hold_gen1', {}, 'gen1' },
    { 'hold_gen3', {}, 'gen3' },
}
for pass = 1, 2 do
    for i = 0, 7 do
        table.insert(AB_STEPS, { 'p' .. pass .. '_' .. i, {}, 'pan' .. i })
    end
end
