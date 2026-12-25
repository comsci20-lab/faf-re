-- A short look at the marks for tuning: scene 'hurt' (16 s of shelling), then play height, close, very close and low,
-- and the same views without the marks.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = {
    play = { 48, 1.1, 0, 0, 2 }, close = { 14, 0.8, 0, 2, 0 }, near = { 7, 1.0, 0, 0, 2 }, pile = { 16, 0.95, 0, 11.5, -7 }, pilelow = { 14, 0.5, 0, 11.5, -7 }, low = { 30, 0.35, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_HitMarks 1' }, 'play' },
    { 'firing', {}, 'play' }, { 'firing2', {}, 'play' }, { 'play', {}, 'play' },
    { 'pile', {}, 'pile' }, { 'pilelow', {}, 'pilelow' }, { 'close', {}, 'close' }, { 'near', {}, 'near' }, { 'low', {}, 'low' },
    -- the game's own scorches alone
    { 'low_off', { 'ren_HitMarks 0' }, 'low' }, { 'pile_off', {}, 'pile' }, { 'near_off', {}, 'near' }, { 'close_off', {}, 'close' },
    { 'end', { 'ren_HitMarks 1' }, 'play' },
}
