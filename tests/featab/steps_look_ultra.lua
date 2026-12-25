-- The saved Ultra profile without weather, from views like the reference pictures' (steps_look_vsref2.lua without its switches).
AB_PRESETS = {
    close = { 18, 0.5, 0, -20, 4 },
    low = { 22, 0.22, 200, -15, 10 },
    horizon = { 70, 0.12, 160, 0, 0 },
    play = { 60, 0.95, 0, 0, 0 },
}
AB_STEPS = { { 'warm', { 'ren_Weather 0' }, 'close' }, { 'close', {}, 'close' }, { 'low', {}, 'low' }, { 'horizon', {}, 'horizon' }, { 'play', {}, 'play' } }
