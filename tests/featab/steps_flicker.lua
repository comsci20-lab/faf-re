-- Whole-frame brightness flashes on a bright map: one system off per step, back on in the next, all lights off, from
-- above. On Z-D Rasty Lite (2026-12-21) only nosky held the ground steady: the clouds' shadows (ren_CloudShadows) run on
-- game time, and the rig's game runs fast.
AB_PRESETS = {
    over = { 45, 0.95, 0, 0, 0 },
}
OFF = { 'ren_DynLights 0', 'ren_DynamicLights 0', 'ren_RayBounce 0' }
AB_STEPS = {
    { 'warm', OFF, 'over' },
    { 'base1', {}, 'over' },
    { 'nosky', { 'ren_SkySim 0', 'ren_Clouds 0' }, 'over' },
    { 'base2', { 'ren_SkySim 1', 'ren_Clouds 1' }, 'over' },
    { 'noao', { 'ren_RayAo 0' }, 'over' },
    { 'base3', { 'ren_RayAo 1' }, 'over' },
    { 'nograde', { 'ren_Grade 0' }, 'over' },
    { 'base4', { 'ren_Grade 1' }, 'over' },
    { 'noray', { 'ren_RayTracing 0' }, 'over' },
    { 'base5', { 'ren_RayTracing 1' }, 'over' },
}
