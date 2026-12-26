-- Falling snow over the mark a commander's arrival leaves (a scorch and a crater's relief at the start position): it should
-- whiten with the ground round it at every amount and distance, never stand in the snow as a dark or bare ring, and the snow
-- should end in no line at the mark's edge. The mark is laid in the game's first seconds, before the first step.
-- Run with -Scene acu (the commander stays where it arrived), -Hold 6 and -Tx/-Ty/-Tz at the start position of army 1
-- (-Scene scan logs it), on a map with level ground there.
-- Run twice: with Craters and burnt ground on in the preferences (-Prefs) and with it off. The setting counts from the moment
-- the mark is laid, so no step changes it here: on, the mark is ren_HitMarks's; off, the game's own decals.
-- A 'fall' step adds hold / ramp = 0.15 of snow (its last frame has the amount in its name); the views after it stand still.
-- The snow is held before the camera moves: a step's commands run four seconds after a change of view.
AB_PRESETS = { close = { 22, 0.8, 0, 0, 0 }, play = { 60, 1.1, 0, 0, 2 }, far = { 180, 1.2, 0, 0, 4 } }
AB_STEPS = {
    { 'bare_far', { 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_Weather 0', 'ren_WeatherRampSeconds 40' }, 'far' },
    { 'bare_play', {}, 'play' }, { 'bare_close', {}, 'close' },
    { 'fall_15', { 'ren_Weather 2' }, 'close' }, { 'fall_30', {}, 'close' },
    { 's30_close', { 'ren_WeatherRampSeconds 100000' }, 'close' }, { 's30_play', {}, 'play' }, { 's30_far', {}, 'far' },
    { 'fall_45', { 'ren_WeatherRampSeconds 40' }, 'close' },
    { 's45_close', { 'ren_WeatherRampSeconds 100000' }, 'close' }, { 's45_play', {}, 'play' }, { 's45_far', {}, 'far' },
    { 'fall_60', { 'ren_WeatherRampSeconds 40' }, 'close' },
    { 's60_close', { 'ren_WeatherRampSeconds 100000' }, 'close' }, { 's60_play', {}, 'play' }, { 's60_far', {}, 'far' },
    { 'fall_75', { 'ren_WeatherRampSeconds 40' }, 'close' },
    { 's75_close', { 'ren_WeatherRampSeconds 100000' }, 'close' }, { 's75_play', {}, 'play' }, { 's75_far', {}, 'far' },
    { 'fall_90', { 'ren_WeatherRampSeconds 40' }, 'close' }, { 'fall_100', {}, 'close' },
    { 's100_play', {}, 'play' }, { 's100_far', {}, 'far' },
    { 'melt_85', { 'ren_WeatherRampSeconds 20', 'ren_Weather 0' }, 'close' }, { 'melt_70', {}, 'close' }, { 'melt_55', {}, 'close' },
}
