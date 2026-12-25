-- Small stones that blink, very close on sand: scene 'hurt', the view of steps_tune's 'near' reached the same way
-- (from 'close'), then the stones drawn in the debug colour, without stones, and without the anti-aliasing, to tell
-- what the blinking shape is.
AB_PRESETS = { play = { 48, 1.1, 0, 0, 2 }, close = { 14, 0.8, 0, 2, 0 }, near = { 7, 1.0, 0, 0, 2 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1' }, 'play' },
    { 'close', {}, 'close' },
    { 'near', {}, 'near' },
    { 'near_debug', { 'ren_GrassDebug 1' }, 'near' },
    { 'near_nostones', { 'ren_GrassDebug 0', 'ren_GrassStones 0' }, 'near' },
    { 'near_notaa', { 'ren_GrassStones 1', 'ren_Taa 0' }, 'near' },
    { 'near_nomarks', { 'ren_Taa 1', 'ren_HitMarks 0' }, 'near' },
    { 'end', { 'ren_HitMarks 1' }, 'play' },
}
