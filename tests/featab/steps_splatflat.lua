-- The large battle with kept splat corners compared with fresh ones (ren_SplatCornersKept 2) while the ground under
-- the fight is raised and lowered (FlattenMapRect): the log must hold no "splat corners: a kept corner" line, and the
-- marks must lie on the changed ground.
AB_PRESETS = {
    close = { 30, 0.9, 0, 0, 0 },
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm1', { 'ren_MaxFps 1000', 'ren_RenderScale 1', 'ren_SplatCornersKept 2' }, 'mid' },
    { 'before', {}, 'mid' },
    { 'raised', { 'SimLua FlattenMapRect(347, 402, 40, 40, 41)' }, 'mid' },
    { 'raised_close', {}, 'close' },
    { 'lowered', { 'SimLua FlattenMapRect(347, 402, 40, 40, 35)' }, 'mid' },
    { 'lowered_close', {}, 'close' },
}
