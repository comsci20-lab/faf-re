-- Craters of the largest explosions: scene 'bigblast' lays the decals of a strategic missile on the target, of a
-- commander's death 45 units east of it and of a tank shell 38 units south, at 12 s of game time.
AB_PRESETS = {
    both = { 130, 1.2, 0, 22, 0 },
    nuke = { 70, 1.1, 0, 0, 0 }, nukeclose = { 22, 0.8, 0, 0, 0 }, nukeedge = { 20, 0.8, 0, 24, 0 },
    acu = { 34, 1.0, 0, 45, 0 }, acuclose = { 14, 0.8, 0, 45, 0 },
    shell = { 14, 0.8, 0, 0, 38 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1' }, 'both' },
    { 'wait', {}, 'both' },
    { 'both', {}, 'both' },
    { 'nuke', {}, 'nuke' },
    { 'nuke_close', {}, 'nukeclose' },
    { 'nuke_edge', {}, 'nukeedge' },
    { 'nuke_nomarks', { 'ren_HitMarks 0' }, 'nuke' },
    { 'acu', { 'ren_HitMarks 1' }, 'acu' },
    { 'acu_close', {}, 'acuclose' },
    { 'shell', {}, 'shell' },
    { 'end', {}, 'both' },
}
