-- steps_brightbattle.lua for Direct3D 11: the lit effects compile in the background there (20 to 30 s after the lights
-- are switched on), so the lights go on first and the steps wait for them.
AB_PRESETS = {
    mid = { 32, 0.9, 0, 0, 0 },
    close = { 18, 0.8, 0, 0, 0 },
}
OFF = { 'ren_DynLights 0', 'ren_DynamicLights 0', 'ren_RayBounce 0', 'ren_CloudShadows 0' }
AB_STEPS = {
    { 'compile1', { 'ren_DynLights 3', 'ren_DynamicLights 0', 'ren_RayBounce 0', 'ren_CloudShadows 0' }, 'mid' },
    { 'compile2', {}, 'mid' },
    { 'compile3', {}, 'mid' },
    { 'compile4', {}, 'mid' },
    { 'compile5', {}, 'mid' },
    { 'compile6', {}, 'mid' },
    { 'dyn3_mid', {}, 'mid' },
    { 'off_mid', OFF, 'mid' },
    { 'dyn4_close', { 'ren_DynLights 4' }, 'close' },
    { 'off_close', OFF, 'close' },
}
