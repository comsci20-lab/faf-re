-- Weapon and projectile lights on a bright map (Z-D Rasty Lite, the battlestill scene firing, not paused): each light
-- quality against none over many frames, from a player's height and closer. Cloud shadows off: they darken the view.
AB_PRESETS = {
    mid = { 32, 0.9, 0, 0, 0 },
    close = { 18, 0.8, 0, 0, 0 },
}
OFF = { 'ren_DynLights 0', 'ren_DynamicLights 0', 'ren_RayBounce 0', 'ren_CloudShadows 0' }
AB_STEPS = {
    { 'warm', OFF, 'mid' },
    { 'off_mid', OFF, 'mid' },
    { 'dyn3_mid', { 'ren_DynLights 3' }, 'mid' },
    { 'dyn4_mid', { 'ren_DynLights 4' }, 'mid' },
    { 'dyn4_close', {}, 'close' },
    { 'off_close', OFF, 'close' },
    { 'ss_close', { 'ren_DynamicLights 1' }, 'close' },
    { 'ss_mid', {}, 'mid' },
    { 'off_mid2', OFF, 'mid' },
}
