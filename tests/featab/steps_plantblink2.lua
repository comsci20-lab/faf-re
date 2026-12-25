-- What blinks in the paused view along the ground: each part of the ground cover off in turn, then no anti-aliasing.
AB_PRESETS = {
    along = { 30, 0.22, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_Grass 1', 'ren_GrassStones 1', 'ren_GrassPlants 1', 'ren_GrassWind 0', 'ren_Taa 1', 'ren_HdrAutoExposure 0' }, 'along' },
    { 'all', {}, 'along' },
    { 'nostones', { 'ren_GrassStones 0' }, 'along' },
    { 'noplants', { 'ren_GrassStones 1', 'ren_GrassPlants 0' }, 'along' },
    { 'nograss', { 'ren_Grass 0' }, 'along' },
    { 'notaa', { 'ren_Grass 1', 'ren_GrassPlants 1', 'ren_Taa 0' }, 'along' },
}
