-- The paused large battle with ren_ParticleBatch 1 (each bucket gathered into one draw; start the game with it on, so
-- that the gathered copies are those the fight left) and 0 (each pooled particle buffer drawn on its own),
-- alternating at a player's height and close: the frames of one view must be the same.
AB_PRESETS = {
    close = { 30, 0.9, 0, 0, 0 },
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'mid_one_a', {}, 'mid' },
    { 'mid_each_a', { 'ren_ParticleBatch 0' }, 'mid' },
    { 'mid_one_b', { 'ren_ParticleBatch 1' }, 'mid' },
    { 'mid_each_b', { 'ren_ParticleBatch 0' }, 'mid' },
    { 'close_one_a', { 'ren_ParticleBatch 1' }, 'close' },
    { 'close_each_a', { 'ren_ParticleBatch 0' }, 'close' },
    { 'close_one_b', { 'ren_ParticleBatch 1' }, 'close' },
    { 'close_each_b', { 'ren_ParticleBatch 0' }, 'close' },
}
