-- Small stones seen very close on sand, held still: anything that changes from frame to frame blinks. Run once paused
-- and once with the game running to tell what the blinking follows.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = { near = { 7, 1.0, 0, 0, 2 }, close = { 14, 0.8, 0, 2, 0 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0' }, 'near' },
    { 'near', {}, 'near' }, { 'close', {}, 'close' },
}
