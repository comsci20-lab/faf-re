-- S8.9: with the game running at normal speed, which feature the twice-a-second 40-55 ms frames follow: each step turns
-- one off for a long hold (the first window after a change holds its rebuild), then back on.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 1',
}
AB_PRESETS = {
    play = { 80, 0.85, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'play' },
    { 'base', {}, 'play' },
    { 'dyn0', { 'ren_DynLights 0' }, 'play' },
    { 'ao0', { 'ren_DynLights 3', 'ren_AmbientOcclusion 0' }, 'play' },
    { 'sky0', { 'ren_AmbientOcclusion 4', 'ren_SkySim 0', 'ren_Clouds 0' }, 'play' },
    { 'grass0', { 'ren_SkySim 1', 'ren_Clouds 1', 'ren_Grass 0' }, 'play' },
    { 'watersim0', { 'ren_Grass 1', 'ren_WaterSim 0' }, 'play' },
    { 'shadows0', { 'ren_WaterSim 1', 'ren_Shadows 0' }, 'play' },
    { 'hdr0', { 'ren_Shadows 1', 'ren_Hdr 0' }, 'play' },
    { 'base2', { 'ren_Hdr 1' }, 'play' },
}
