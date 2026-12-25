-- Grass seen from high up: the meadow at play height and four heights above it, with the far-view strokes
-- (ren_GrassCarpet) and without, in a held game.
AB_PRESETS = {
    play = { 48, 1.1, 0, 0, 2 }, h90 = { 90, 1.2, 0, 0, 0 }, h150 = { 150, 1.3, 0, 0, 0 }, h240 = { 240, 1.4, 0, 0, 0 },
    h400 = { 400, 1.45, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1' }, 'play' },
    { 'play', {}, 'play' }, { 'h90', {}, 'h90' }, { 'h150', {}, 'h150' }, { 'h240', {}, 'h240' }, { 'h400', {}, 'h400' },
    { 'off400', { 'ren_GrassCarpet 0' }, 'h400' }, { 'off240', {}, 'h240' }, { 'off150', {}, 'h150' },
    { 'off90', {}, 'h90' }, { 'offplay', {}, 'play' },
    { 'end', { 'ren_GrassCarpet 0.7' }, 'play' },
}
