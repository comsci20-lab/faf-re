-- Shield waves (ren_ShieldRipples) while the 'shieldhits' scene fires: from play height, close on the two domes that
-- overlap, low from the side, and without the waves for comparison.
AB_PRESETS = {
    play = { 75, 1.0, 0, 8, 0 },
    close = { 44, 0.75, 0, 0, 0 },
    low = { 50, 0.4, 0.6, 0, 0 },
    apart = { 40, 0.8, 0, 46, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_ShieldRipples 1', 'ren_ShieldRipplesDebug 1', 'ren_Ui 0' }, 'play' },
    { 'play', {}, 'play' }, { 'close', {}, 'close' }, { 'low', {}, 'low' }, { 'apart', {}, 'apart' },
    { 'off', { 'ren_ShieldRipples 0' }, 'close' },
}
