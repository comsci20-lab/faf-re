-- The dark slanted band on the far hill (horizon view): is it a shadow, which shadow path draws it, and does it stay
-- on the map when the camera moves.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_WaterSim 1', 'ren_WaterDetail 1',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
    turned = { 70, 0.12, 175, 0, 0 },
    closer = { 70, 0.12, 160, -40, -110 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'all_horizon', {}, 'horizon' },
    { 'all_turned', {}, 'turned' },
    { 'all_closer', {}, 'closer' },
    { 'shadows0_horizon', { 'ren_Shadows 0' }, 'horizon' },
    { 'ground0_horizon', { 'ren_Shadows 1', 'ren_ShadowGround 0' }, 'horizon' },
    { 'cull0_horizon', { 'ren_ShadowGround 1', 'ren_ShadowCasterCull 0' }, 'horizon' },
    { 'casc0filter0_horizon', { 'ren_ShadowCasterCull 1', 'ren_ShadowCascades 0', 'ren_ShadowFilter 0' }, 'horizon' },
    { 'casc0filter0ml0_horizon', { 'ren_ModernLighting 0' }, 'horizon' },
    { 'stable0_horizon', { 'ren_ModernLighting 1', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_ShadowStable 0' }, 'horizon' },
}
