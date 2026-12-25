-- The dynamic lights' field in a view along the ground with the horizon in it: what changes far off with the lights
-- on and off (the field's window ends some way out), in two directions; then the Exposure option's end values.
AB_PRESETS = { play = { 48, 1.1, 0, 0, 2 }, low = { 60, 0.22, 0, 0, 0 }, lowTurned = { 60, 0.22, 1.6, 0, 0 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_DynLights 1' }, 'play' },
    { 'low_on', {}, 'low' },
    { 'low_off', { 'ren_DynLights 0' }, 'low' },
    { 'turned_off', {}, 'lowTurned' },
    { 'turned_on', { 'ren_DynLights 1' }, 'lowTurned' },
    { 'turned_nosun', { 'ren_DynLightsSunShadows 0' }, 'lowTurned' },
    { 'turned_nohills', { 'ren_DynLightsSunShadows 1', 'ren_ShadowHills 0' }, 'lowTurned' },
    { 'turned_back', { 'ren_ShadowHills 1' }, 'lowTurned' },
    { 'bright', { 'ren_HdrExposure 2.4' }, 'play' },
    { 'dark', { 'ren_HdrExposure 0.55' }, 'play' },
    { 'normal', { 'ren_HdrExposure 1' }, 'play' },
    { 'end', {}, 'play' },
}
