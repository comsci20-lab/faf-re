-- Lying snow on tessellated hills from further and further away: one paused moment on Z-D Rasty Lite, the camera over
-- the start, pulled back in steps, then the widest view with the ground's tessellation off. The snow on the hillsides
-- should look the same at every distance, with no triangles of bare ground showing through it.
AB_PRESETS = {
    z110 = { 110, 1.0, 0, 0, 0 },
    z150 = { 150, 1.0, 0, 0, 0 },
    z200 = { 200, 1.0, 0, 0, 0 },
    z260 = { 260, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'z110', { 'ren_TerrainTessellation 1' }, 'z110' },
    { 'z150', {}, 'z150' },
    { 'z200', {}, 'z200' },
    { 'z260', {}, 'z260' },
    { 'z200_flat', { 'ren_TerrainTessellation 0' }, 'z200' },
    { 'end', { 'ren_TerrainTessellation 1' }, 'z110' },
}
