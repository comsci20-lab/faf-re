-- Which feature draws the dark band on the far hill (horizon view) and the straight seams in the water (strategic
-- zoom): High look first, then one addition off at a time, then everything off (the shipped look).
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_WaterSim 1', 'ren_WaterDetail 1',
    'ren_WaterSSR 1', 'ren_WaterCaustics 100', 'ren_WaterQuality 3', 'ren_RayWaterReflections 1',
}
OFF = {
    'ren_AmbientOcclusion 0', 'ren_ShadowCascades 0', 'ren_ShadowFilter 0', 'ren_Taa 0', 'ren_Sharpen 0', 'ren_Grade 0',
    'ren_Atmosphere 0', 'ren_BloomWide 0', 'ren_DynLights 0', 'ren_Hdr 0', 'ren_ModernLighting 0', 'ren_SkySim 0',
    'ren_Clouds 0', 'ren_Grass 0', 'ren_TerrainTessellation 0', 'ren_WaterSim 0', 'ren_WaterDetail 0', 'ren_WaterSSR 0',
    'ren_WaterCaustics 0', 'ren_WaterQuality 0', 'ren_RayWaterReflections 0',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
    strategic = { 700, 1.45, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'all_horizon', {}, 'horizon' },
    { 'tess0_horizon', { 'ren_TerrainTessellation 0' }, 'horizon' },
    { 'casc0_horizon', { 'ren_TerrainTessellation 1', 'ren_ShadowCascades 0' }, 'horizon' },
    { 'ml0_horizon', { 'ren_ShadowCascades 3', 'ren_ModernLighting 0' }, 'horizon' },
    { 'atmo0_horizon', { 'ren_ModernLighting 1', 'ren_Atmosphere 0' }, 'horizon' },
    { 'sky0_horizon', { 'ren_Atmosphere 1', 'ren_SkySim 0', 'ren_Clouds 0' }, 'horizon' },
    { 'shipped_horizon', OFF, 'horizon' },
    { 'shipped_strategic', {}, 'strategic' },
    { 'all_strategic', LOOK, 'strategic' },
    { 'sim0_strategic', { 'ren_WaterSim 0' }, 'strategic' },
    { 'detail0_strategic', { 'ren_WaterSim 1', 'ren_WaterDetail 0' }, 'strategic' },
    { 'ssr0_strategic', { 'ren_WaterDetail 1', 'ren_WaterSSR 0', 'ren_RayWaterReflections 0' }, 'strategic' },
    { 'caus0_strategic', { 'ren_WaterSSR 1', 'ren_RayWaterReflections 1', 'ren_WaterCaustics 0' }, 'strategic' },
    { 'q0_strategic', { 'ren_WaterCaustics 100', 'ren_WaterQuality 0' }, 'strategic' },
}
