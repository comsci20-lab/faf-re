-- The sea seen flat from far off with the game running: flicker of the waves near the horizon.
AB_PRESETS = {
    along = { 30, 0.22, 0, 0, 0 },
    flat = { 60, 0.16, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_Grass 0', 'ren_Taa 1', 'ren_HdrAutoExposure 0' }, 'along' },
    { 'along', {}, 'along' },
    { 'flat', {}, 'flat' },
}
