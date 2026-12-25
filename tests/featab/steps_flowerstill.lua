-- One meadow view held still for the plants: with the frames smoothed, as drawn, and from other heights.
AB_PRESETS = { close = { 40, 0.8, 0, 0, 60 }, near = { 15, 0.7, 0, 9, 52 }, play = { 90, 1.2, 0, 0, 60 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0' }, 'close' },
    { 'base', {}, 'close' },
    { 'raw', { 'ren_TaaHistory 0' }, 'close' },
    { 'near', { 'ren_TaaHistory 0.9' }, 'near' },
    { 'play', {}, 'play' },
}
