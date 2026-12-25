-- The whole map from the farthest zoom with the bloom on (the capture profile has it off): everything as at Ultra,
-- then each part of the glow off in turn, to find which one blinks. Frames every tenth of a second.
AB_PRESETS = {
    far = { 1600, 1.45, 0, -160, 166 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_Hdr 1', 'ren_HdrAutoExposure 1', 'ren_Bloom true', 'ren_BloomWide 1',
        'ren_HdrBloom 0.4', 'ren_CloudShadows 0', 'ren_Taa 1' }, 'far' },
    { 'all', {}, 'far' },
    { 'nohdrbloom', { 'ren_HdrBloom 0' }, 'far' },
    { 'nowide', { 'ren_HdrBloom 0.4', 'ren_BloomWide 0' }, 'far' },
    { 'notaa', { 'ren_BloomWide 1', 'ren_Taa 0' }, 'far' },
    { 'noae', { 'ren_Taa 1', 'ren_HdrAutoExposure 0' }, 'far' },
    { 'nobloom', { 'ren_HdrAutoExposure 1', 'ren_Bloom false' }, 'far' },
}
