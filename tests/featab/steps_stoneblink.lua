-- Stones and grass on grainy ground with the game paused and no wind: anything that changes from frame to frame blinks.
AB_PRESETS = {
    play = { 30, 1.0, 0, 0, 0 },
    low = { 14, 0.7, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_Grass 1', 'ren_GrassStones 1', 'ren_GrassWind 0', 'ren_Taa 1', 'ren_HdrAutoExposure 0' }, 'play' },
    { 'play', {}, 'play' },
    { 'low', {}, 'low' },
}
