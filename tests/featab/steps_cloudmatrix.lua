-- Cloud shadows off and at 0.45 with shadow cascades off/3 and modern lighting off/on, at a player's height and low:
-- the clouds must dim lit ground and leave ground already in shadow about as it is in every combination.
AB_PRESETS = {
    play = { 90, 1.0, 0, 0, 0 },
    low = { 40, 0.6, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_HdrAutoExposure 0', 'ren_HdrBloom 0', 'ren_Weather 0', 'ren_ShadowCascades 3', 'ren_ModernLighting 1', 'ren_CloudShadows 0' }, 'play' },
    { 'ml1_c3_off', {}, 'play' },
    { 'ml1_c3_on', { 'ren_CloudShadows 0.45' }, 'play' },
    { 'ml1_c3_on_low', {}, 'low' },
    { 'ml1_c3_off_low', { 'ren_CloudShadows 0' }, 'low' },
    { 'ml1_c0_off', { 'ren_ShadowCascades 0' }, 'play' },
    { 'ml1_c0_on', { 'ren_CloudShadows 0.45' }, 'play' },
    { 'ml0_c0_on', { 'ren_ModernLighting 0' }, 'play' },
    { 'ml0_c0_off', { 'ren_CloudShadows 0' }, 'play' },
    { 'ml0_c3_off', { 'ren_ShadowCascades 3' }, 'play' },
    { 'ml0_c3_on', { 'ren_CloudShadows 0.45' }, 'play' },
}
