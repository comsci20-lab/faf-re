-- Moving, firing units with temporal anti-aliasing and bloom, at the game's own speed: does glow trail behind them?
AB_PRESETS = {
    mid = { 40, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_Taa 1', 'ren_Bloom true', 'ren_BloomWide 1', 'ren_Hdr 1', 'ren_HdrBloom 0.4', 'ren_HdrAutoExposure 0' }, 'mid' },
    { 'taa', {}, 'mid' },
    { 'notaa', { 'ren_Taa 0' }, 'mid' },
}
