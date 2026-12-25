-- Fresh wrecks with the glow (ren_WreckGlow), cooling down. The scene kills the units at 16 s of game time.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = {
    near = { 30, 0.9, 0, 3, 5 },
    close = { 9, 0.7, 0, 2.5, -3 },
    factory = { 22, 0.85, 0, 7, 9 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_WreckGlow 1' }, 'near' },
    { 'a', {}, 'near' }, { 'b', {}, 'near' }, { 'c', {}, 'close' }, { 'd', {}, 'factory' },
}
