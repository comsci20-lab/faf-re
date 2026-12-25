-- Weapon and explosion lights in a paused battle, so every step shows the same flashes: none, held to the ground's own
-- brightness, nearly unheld; for the lights in the materials, then for the screen-space ones; with automatic exposure.
AB_PRESETS = {
    mid = { 34, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1', 'ren_HdrBloom 0', 'ren_DynamicLights 0', 'ren_DynLights 4' }, 'mid' },
    { 'none', { 'ren_DynLights 0' }, 'mid' },
    { 'held', { 'ren_DynLights 4', 'ren_DynLightsRelative 0.8' }, 'mid' },
    { 'unheld', { 'ren_DynLightsRelative 4' }, 'mid' },
    { 'screen_held', { 'ren_DynLights 0', 'ren_DynamicLights 1', 'ren_DynLightsRelative 0.8' }, 'mid' },
    { 'screen_unheld', { 'ren_DynLightsRelative 4' }, 'mid' },
}
