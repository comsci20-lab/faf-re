-- T4: what moving ships, hover tanks, shots and explosions do to the water (scene 'navalbattle', game running): from
-- above close and mid, the strategic zoom, and low over the water, 8 s each.
AB_PRESETS = {
    top_close = { 32, 1.0, 0, 0, 0 },
    top_mid = { 70, 1.0, 0, 0, 0 },
    strategic = { 180, 1.2, 0, 0, 0 },
    low_close = { 30, 0.42, 20, -10, 20 },
    low_far = { 60, 0.35, 200, 0, -30 },
}
AB_STEPS = {
    { 'warm', { 'ren_CloudShadows 0' }, 'top_mid' },
    { 'top_close', {}, 'top_close' },
    { 'top_mid', {}, 'top_mid' },
    { 'strategic', {}, 'strategic' },
    { 'low_close', {}, 'low_close' },
    { 'low_far', {}, 'low_far' },
    { 'top_close2', {}, 'top_close' },
}
