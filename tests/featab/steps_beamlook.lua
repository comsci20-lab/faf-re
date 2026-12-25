-- Build beams held on (FEATAB_SLOWBUILD): their light on the ground held to the ground's own brightness, nearly
-- unheld (the old look) and off, on grass and bare ground; then the grass blades up close.
AB_PRESETS = {
    mid = { 26, 1.0, 0, -6, 6 },
    close = { 7, 0.8, 0, 2, -8 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_Grass 1', 'ren_DynLights 4' }, 'mid' },
    { 'held', { 'ren_DynLightsRelative 0.8' }, 'mid' },
    { 'unheld', { 'ren_DynLightsRelative 4' }, 'mid' },
    { 'nolights', { 'ren_DynLights 0' }, 'mid' },
    { 'bare_unheld', { 'ren_DynLights 4', 'ren_Grass 0' }, 'mid' },
    { 'bare_held', { 'ren_DynLightsRelative 0.8' }, 'mid' },
    { 'close', { 'ren_Grass 1' }, 'close' },
}
