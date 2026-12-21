-- The ray-traced features one at a time against all off (run paused, -PauseAt, so frames compare). The shore preset
-- looks at the water nearest the start on SCMP_009 (the scan scene's "water at 716.3 390.3" from a start of 672.5,
-- 346.5); move it for another map. Ray water replaces the marched reflections (ren_WaterSSR, on by default), so
-- 'water' against 'shoreoff' compares the two; 'rayonly' against 'nossr' shows the traced reflections alone. The
-- 'noshadow' steps run the ray features with shadows off, where the scene is built from the view's batch.
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    shore = { 30, 0.35, 0, 44, 44 },
}
OFF = { 'ren_RayAo 0', 'ren_RayBounce 0', 'ren_RayWaterReflections 0' }
AB_STEPS = {
    { 'warm', OFF, 'close' },
    { 'off', OFF, 'close' },
    { 'ao', { 'ren_RayAo 1' }, 'close' },
    { 'bounce', { 'ren_RayAo 0', 'ren_RayBounce 1' }, 'close' },
    { 'off2', OFF, 'close' },
    { 'shoreoff', OFF, 'shore' },
    { 'water', { 'ren_RayWaterReflections 1' }, 'shore' },
    { 'shoreoff2', OFF, 'shore' },
    { 'nossr', { 'ren_WaterSSR 0' }, 'shore' },
    { 'rayonly', { 'ren_RayWaterReflections 1' }, 'shore' },
    { 'ssrback', { 'ren_RayWaterReflections 0', 'ren_WaterSSR 1' }, 'shore' },
    { 'noshadowoff', { 'ren_Shadows 0' }, 'close' },
    { 'noshadowao', { 'ren_RayAo 1' }, 'close' },
    { 'noshadowoff2', { 'ren_RayAo 0' }, 'close' },
    { 'noshadowbounce', { 'ren_RayBounce 1' }, 'close' },
    { 'noshadowoff3', { 'ren_RayBounce 0' }, 'close' },
    { 'shadowback', { 'ren_Shadows 1' }, 'close' },
    -- past the shadow range: the close view with the range cut to 10
    { 'lodoff', { 'ren_ShadowLOD 10' }, 'close' },
    { 'lodao', { 'ren_RayAo 1' }, 'close' },
    { 'lodoff2', { 'ren_RayAo 0' }, 'close' },
    { 'lodback', { 'ren_ShadowLOD 250' }, 'close' },
    -- shadow fidelity 0 (the option's Off): the shadow renderer has no map
    { 'fid0off', { 'shadow_Fidelity 0' }, 'close' },
    { 'fid0ao', { 'ren_RayAo 1' }, 'close' },
    { 'fid0off2', { 'ren_RayAo 0' }, 'close' },
}
