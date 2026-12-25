-- SH.2: which shadow setting the far-hill rectangle follows (map sun, horizon view): cascade count and split,
-- out-of-view hill casters, filter level.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1', 'ren_GrassWind 0', 'ren_SunTestElevation 0',
    'ren_ShadowFilterGroundSlope 0',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
}
BASE = { 'ren_ShadowCascades 3', 'ren_ShadowCascadeSplit 0.5', 'ren_ShadowGround 1', 'ren_ShadowFilter 3' }
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'base', BASE, 'horizon' },
    { 'casc0', { 'ren_ShadowCascades 0' }, 'horizon' },
    { 'casc1', { 'ren_ShadowCascades 1' }, 'horizon' },
    { 'casc2', { 'ren_ShadowCascades 2' }, 'horizon' },
    { 'split03', { 'ren_ShadowCascades 3', 'ren_ShadowCascadeSplit 0.3' }, 'horizon' },
    { 'split07', { 'ren_ShadowCascadeSplit 0.7' }, 'horizon' },
    { 'ground0', { 'ren_ShadowCascadeSplit 0.5', 'ren_ShadowGround 0' }, 'horizon' },
    { 'filter1', { 'ren_ShadowGround 1', 'ren_ShadowFilter 1' }, 'horizon' },
    { 'filter2', { 'ren_ShadowFilter 2' }, 'horizon' },
    { 'filter4', { 'ren_ShadowFilter 4' }, 'horizon' },
    { 'tess0', { 'ren_ShadowFilter 3', 'ren_TerrainTessellation 0' }, 'horizon' },
    { 'base2', BASE, 'horizon' },
}
