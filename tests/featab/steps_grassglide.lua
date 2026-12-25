-- The far-view grass under a moving camera: a slow glide at two heights and a rise from 90 to 240, to see whether
-- the blades shimmer or pop as the view moves.
AB_PRESETS = {
    play = { 48, 1.1, 0, 0, 2 }, h150 = { 150, 1.3, 0, 0, 0 }, east150 = { 150, 1.3, 0, 25, 0, 4 },
    h240 = { 240, 1.4, 0, 0, 0 }, east240 = { 240, 1.4, 0, 40, 0, 4 }, h90 = { 90, 1.2, 0, 0, 0 },
    rise = { 240, 1.4, 0, 0, 0, 4 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1' }, 'play' },
    { 'h150', {}, 'h150' }, { 'glide150', {}, 'east150' },
    { 'h240', {}, 'h240' }, { 'glide240', {}, 'east240' },
    { 'h90', {}, 'h90' }, { 'rise', {}, 'rise' },
    { 'end', {}, 'play' },
}
