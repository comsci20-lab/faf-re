-- Rain on units and ground (ren_Weather 1 and 3): close views of units while it rains, for the streams down their
-- sides and the drops bursting on the ground, then the changing weather and the weather a map gives (4, 5).
AB_PRESETS = {
    low = { 14, 0.7, 0, 0, 0 },
    close = { 30, 0.9, 0, 0, 0 },
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'dry', { 'ren_Weather 0', 'ren_WeatherRampSeconds 4' }, 'low' },
    { 'rain_low', { 'ren_Weather 1' }, 'low' },
    { 'rain_close', {}, 'close' },
    { 'rain_mid', {}, 'mid' },
    { 'storm_low', { 'ren_Weather 3' }, 'low' },
    { 'storm_mid', {}, 'mid' },
    { 'from_map', { 'ren_Weather 4' }, 'close' },
    { 'changing', { 'ren_Weather 5' }, 'close' },
    { 'end', { 'ren_Weather 0', 'ren_WeatherRampSeconds 60' }, 'close' },
}
