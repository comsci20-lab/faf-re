-- Grass blinking with a still camera while the game runs (steps_grassblink.lua paused it): the sky and the cloud
-- shadows on as at High, no wind, a close camera; TAA on, then off.
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Grade 1',
    'ren_TextureAnisotropy 16', 'ren_Atmosphere 1', 'ren_Hdr 1', 'ren_HdrCurve 2', 'ren_ModernLighting 1',
    'ren_TerrainTessellation 1', 'ren_Grass 1', 'ren_GrassWind 0', 'ren_Weather 0',
}
AB_PRESETS = {
    near = { 9, 0.75, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'near' },
    { 'taa_near', {}, 'near' },
    { 'notaa_near', { 'ren_Taa 0' }, 'near' },
    { 'taa_near2', { 'ren_Taa 1' }, 'near' },
}
