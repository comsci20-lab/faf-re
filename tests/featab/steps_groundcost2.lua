-- GPU cost of the stones and plants, the clouds' shadows, the snow and the far water, at the game's own speed.
AB_PRESETS = {
    mid = { 38, 1.0, 0, 0, 0 },
    low = { 14, 0.4, 0, 0, 0 },
    far = { 60, 0.16, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_Grass 1', 'ren_GrassStones 1', 'ren_GrassPlants 1' }, 'mid' },
    { 'grass', { 'ren_GrassStones 0', 'ren_GrassPlants 0' }, 'mid' },
    { 'all', { 'ren_GrassStones 1', 'ren_GrassPlants 1' }, 'mid' },
    { 'low_grass', { 'ren_GrassStones 0', 'ren_GrassPlants 0' }, 'low' },
    { 'low_all', { 'ren_GrassStones 1', 'ren_GrassPlants 1' }, 'low' },
    { 'clouds', { 'ren_Clouds 1', 'ren_CloudShadows 0.45' }, 'mid' },
    { 'far', { 'ren_CloudShadows 0' }, 'far' },
}
