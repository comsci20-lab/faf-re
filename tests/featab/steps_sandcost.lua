-- The desert near and at play height, to measure and see the ground's relief (ren_TerrainTessellation on the command line).
AB_PRESETS = {
    play = { 38, 1.0, 0, 0, 0 },
    low = { 14, 0.6, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_Grass 0' }, 'play' },
    { 'play', {}, 'play' },
    { 'low', {}, 'low' },
}
