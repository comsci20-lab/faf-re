-- The hill band against the terrain margin (world units): the least margin that removes it, and what a larger margin
-- takes from real hill shadows (hills view, low sun side).
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1',
    'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1', 'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0',
    'ren_HdrAutoExposure 1', 'ren_Grass 1', 'ren_TerrainTessellation 1',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
    hills = { 120, 0.6, 200, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'b1_horizon', {}, 'horizon' },
    { 'b2_horizon', { 'ren_ShadowFilterTerrainBias 2' }, 'horizon' },
    { 'b3_horizon', { 'ren_ShadowFilterTerrainBias 3' }, 'horizon' },
    { 'b4_horizon', { 'ren_ShadowFilterTerrainBias 4' }, 'horizon' },
    { 'b4_hills', {}, 'hills' },
    { 'b1_hills', { 'ren_ShadowFilterTerrainBias 1' }, 'hills' },
    { 'b2_hills', { 'ren_ShadowFilterTerrainBias 2' }, 'hills' },
    { 'shipped_hills', { 'ren_ShadowFilterTerrainBias 1', 'ren_ShadowCascades 0', 'ren_ShadowFilter 0' }, 'hills' },
}
