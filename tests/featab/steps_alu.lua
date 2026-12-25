-- Ambient occlusion, the haze and temporal anti-aliasing in a held game from close to far: the same views of two builds,
-- taken once the start's snow has melted and the ground has dried.
AB_PRESETS = {
    play = { 48, 1.1, 0, 0, 2 }, low = { 30, 0.6, 0, 0, 0 }, far = { 150, 1.3, 0, 0, 0 }, slant = { 40, 0.35, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_HdrAutoExposure 0' }, 'play' }, { 'warm2', {}, 'far' },
    { 'warm3', {}, 'play' }, { 'warm4', {}, 'play' },
    { 'play', {}, 'play' }, { 'low', {}, 'low' }, { 'slant', {}, 'slant' }, { 'far', {}, 'far' }, { 'play2', {}, 'play' },
    { 'end', {}, 'play' },
}
