-- The plants among the grass (ren_GrassPlants), the stones' and plants' shadows and what clouds' shadows do to them.
AB_PRESETS = {
    near = { 6, 0.55, 0, 0, 0 },
    low = { 14, 0.4, 0, 0, 0 },
    unit = { 22, 0.75, 0, 0, 0 },
    top = { 18, 1.45, 0, 0, 0 },
    play = { 38, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_Grass 1', 'ren_GrassStones 1', 'ren_GrassPlants 1' }, 'near' },
    { 'near', {}, 'near' },
    { 'low', {}, 'low' },
    { 'unit', {}, 'unit' },
    { 'top', {}, 'top' },
    { 'play', {}, 'play' },
    { 'unit_none', { 'ren_GrassPlants 0' }, 'unit' },
    { 'unit_cloud', { 'ren_GrassPlants 1', 'ren_Clouds 1', 'ren_CloudShadows 1' }, 'unit' },
    { 'play_cloud', {}, 'play' },
}
