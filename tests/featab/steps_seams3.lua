-- The straight seam in the water at strategic zoom comes with the wave simulation: which of its parts draws it, and
-- does it stay on the map or on the screen when the camera moves.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_WaterSim 1', 'ren_WaterDetail 1',
    'ren_WaterSSR 1', 'ren_WaterCaustics 100', 'ren_WaterQuality 3', 'ren_RayWaterReflections 1', 'ren_WaterSimLog 1',
}
AB_PRESETS = {
    strategic = { 700, 1.45, 0, 0, 0 },
    shifted = { 700, 1.45, 0, 60, 40 },
    play = { 160, 1.2, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'strategic' },
    { 'all_strategic', {}, 'strategic' },
    { 'all_shifted', {}, 'shifted' },
    { 'grid0_strategic', { 'ren_WaterGrid 0' }, 'strategic' },
    { 'swell0_strategic', { 'ren_WaterGrid 1', 'ren_WaterSwell 0' }, 'strategic' },
    { 'displace0_strategic', { 'ren_WaterSwell 40', 'ren_WaterDisplace 0' }, 'strategic' },
    { 'foam0_strategic', { 'ren_WaterDisplace 100', 'ren_WaterSimFoam 0' }, 'strategic' },
    { 'strength0_strategic', { 'ren_WaterSimFoam 100', 'ren_WaterSimStrength 0' }, 'strategic' },
    { 'all_play', { 'ren_WaterSimStrength 100' }, 'play' },
    { 'sim0_play', { 'ren_WaterSim 0' }, 'play' },
}
