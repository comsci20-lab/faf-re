-- The world image's brightness ceiling without snow: close and mid on the bare map.
AB_PRESETS = {
    close = { 30, 0.9, 0, 0, 0 },
    mid = { 90, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'bare_close', { 'ren_CloudShadows 0' }, 'close' },
    { 'bare_mid', {}, 'mid' },
}
