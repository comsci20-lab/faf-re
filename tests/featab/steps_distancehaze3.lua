-- The distance haze after its review fixes: off against on at the horizon with HDR off, a clouded horizon, the fog
-- volume and the sky dome off; and at the map's farthest zoom (must stay clear on any map size).
LOOK = {
    'ren_AmbientOcclusion 4', 'ren_ShadowCascades 3', 'ren_ShadowFilter 3', 'ren_Fxaa 0', 'ren_Taa 1', 'ren_Sharpen 0.5',
    'ren_Grade 2', 'ren_GradeColour 0.85', 'ren_GradeContrast 0.15', 'ren_TextureAnisotropy 16', 'ren_Atmosphere 1',
    'ren_BloomWide 1', 'ren_DynLights 3', 'ren_Hdr 1', 'ren_HdrCurve 1', 'ren_ModernLighting 1', 'ren_SkySim 1',
    'ren_Clouds 1', 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_HdrAutoExposure 1', 'ren_HdrBloom 0.4', 'ren_Grass 1',
    'ren_AtmosphereHaze 0',
}
AB_PRESETS = {
    horizon = { 70, 0.12, 160, 0, 0 },
    farthest = { 5000, 1.45, 0, 0, 0 },
    mid = { 300, 1.2, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', LOOK, 'horizon' },
    { 'off_horizon', {}, 'horizon' },
    { 'on_horizon', { 'ren_AtmosphereHaze 0.003' }, 'horizon' },
    { 'off_hdr0_horizon', { 'ren_AtmosphereHaze 0', 'ren_Hdr 0' }, 'horizon' },
    { 'on_hdr0_horizon', { 'ren_AtmosphereHaze 0.003' }, 'horizon' },
    { 'off_cloudy_horizon', { 'ren_AtmosphereHaze 0', 'ren_Hdr 1', 'ren_CloudsCoverage 0.8' }, 'horizon' },
    { 'on_cloudy_horizon', { 'ren_AtmosphereHaze 0.003' }, 'horizon' },
    { 'off_volume_horizon', { 'ren_AtmosphereHaze 0', 'ren_CloudsCoverage 0.5', 'ren_AtmosphereVolume 1' }, 'horizon' },
    { 'on_volume_horizon', { 'ren_AtmosphereHaze 0.003' }, 'horizon' },
    { 'off_dome0_horizon', { 'ren_AtmosphereHaze 0', 'ren_AtmosphereVolume 0', 'ren_SkyDome 0' }, 'horizon' },
    { 'on_dome0_horizon', { 'ren_AtmosphereHaze 0.003' }, 'horizon' },
    { 'off_mid', { 'ren_AtmosphereHaze 0', 'ren_SkyDome 1' }, 'mid' },
    { 'on_mid', { 'ren_AtmosphereHaze 0.003' }, 'mid' },
    { 'off_farthest', { 'ren_AtmosphereHaze 0' }, 'farthest' },
    { 'on_farthest', { 'ren_AtmosphereHaze 0.003' }, 'farthest' },
}
