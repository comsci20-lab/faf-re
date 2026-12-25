-- How dark cloud shadows are beside the shadows of stones, buildings and trees: the play view and a wide one, without
-- and with ren_CloudShadows, and with the legacy lighting for the same views.
AB_PRESETS = { play = { 48, 1.1, 0, 0, 2 }, close = { 14, 0.8, 0, 2, 0 }, wide = { 110, 1.2, 0, 0, 0 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1' }, 'play' },
    { 'play_off', {}, 'play' },
    { 'play_on', { 'ren_CloudShadows 1' }, 'play' },
    { 'close_on', {}, 'close' },
    { 'wide_on', {}, 'wide' },
    { 'wide_off', { 'ren_CloudShadows 0' }, 'wide' },
    { 'end', {}, 'play' },
}
