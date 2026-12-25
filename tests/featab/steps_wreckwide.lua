-- Where the wrecks of the 'wrecks' scene lie: wide views to set the close ones by.
AB_PRESETS = {
    wide = { 90, 1.2, 0, 0, 0 },
    mid = { 45, 1.0, 0, 0, 0 },
    left = { 45, 1.0, 0, -21, 0 },
}
AB_STEPS = {
    { 'wide', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_WreckGlow 1' }, 'wide' },
    { 'mid', {}, 'mid' }, { 'left', {}, 'left' },
}
