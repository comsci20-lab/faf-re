-- The whole map from the farthest zoom (the dark past the map's edge round it): automatic exposure and HDR bloom on
-- as at Ultra, then the exposure off for the map's own brightness. Frames every quarter second for blinking.
LOOK = { 'ren_Weather 0', 'ren_Hdr 1', 'ren_HdrAutoExposure 1' }
AB_PRESETS = {
    far = { 1600, 1.45, 0, -160, 166 },
}
AB_STEPS = {
    { 'warm', LOOK, 'far' },
    { 'far_ae', {}, 'far' },
    { 'far_noae', { 'ren_HdrAutoExposure 0' }, 'far' },
}
