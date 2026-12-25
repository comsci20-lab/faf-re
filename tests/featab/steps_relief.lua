-- The ground's relief on sand, still views: a play height, lower and close.
AB_PRESETS = {
    play = { 60, 1.0, 0, 0, 0 },
    mid = { 30, 0.8, 0, 0, 0 },
    low = { 12, 0.5, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_HdrAutoExposure 0' }, 'play' },
    { 'play', {}, 'play' }, { 'mid', {}, 'mid' }, { 'low', {}, 'low' },
}
