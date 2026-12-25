-- Craters dug into one another, and lying snow on tessellated ground: one paused moment of the large battle on
-- Z-D Rasty Lite (run with the battle paused in mid fight), from play height down to a low view, then the same low
-- view with the ground's tessellation off. Overlapping hits should read as one burnt hollow, and flat snow should
-- show no thin lines of bare ground with the tessellation on.
AB_PRESETS = {
    mid = { 90, 1.0, 0, 0, 0 },
    cluster = { 30, 0.9, 0, -22, 16 },
    low = { 14, 0.7, 0, -22, 16 },
}
AB_STEPS = {
    { 'mid', { 'ren_TerrainTessellation 1' }, 'mid' },
    { 'cluster', {}, 'cluster' },
    { 'low', {}, 'low' },
    { 'low_flat', { 'ren_TerrainTessellation 0' }, 'low' },
    { 'mid_flat', {}, 'mid' },
    { 'end', { 'ren_TerrainTessellation 1' }, 'mid' },
}
