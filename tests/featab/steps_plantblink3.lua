-- What blinks in the paused view along the ground without the ground cover, and without anti-aliasing.
AB_PRESETS = {
    along = { 30, 0.22, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_Grass 0', 'ren_GrassStones 1', 'ren_GrassPlants 1', 'ren_GrassWind 0', 'ren_Taa 1', 'ren_HdrAutoExposure 0' }, 'along' },
    { 'nograss', {}, 'along' },
    { 'all', { 'ren_Grass 1' }, 'along' },
    { 'notaa', { 'ren_Taa 0' }, 'along' },
}
