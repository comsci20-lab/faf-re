-- Automatic exposure against the zoom on a small map: the picture must keep its brightness through the play heights
-- and settle at none only towards the farthest zoom.
AB_PRESETS = {
    z60 = { 60, 1.0, 0, 0, 0 },
    z120 = { 120, 1.1, 0, 0, 0 },
    z200 = { 200, 1.2, 0, 0, 0 },
    z300 = { 300, 1.3, 0, 0, 0 },
    z450 = { 450, 1.5, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1' }, 'z60' },
    { 'z60', {}, 'z60' },
    { 'z120', {}, 'z120' },
    { 'z200', {}, 'z200' },
    { 'z300', {}, 'z300' },
    { 'z450', {}, 'z450' },
    { 'z450_off', { 'ren_HdrAutoExposure 0' }, 'z450' },
    { 'z60_off', {}, 'z60' },
}
