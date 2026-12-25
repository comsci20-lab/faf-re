-- Shield waves with one slow gun on each side ('few' shooters): single waves from close, from just outside a dome and from
-- inside it, at half and double strength, and off.
AB_PRESETS = {
    close = { 44, 0.75, 0, 0, 0 },
    top = { 52, 1.45, 0, 0, 0 },
    near = { 20, 0.5, 0, -9, 0 },
    inside = { 9, 0.45, 0, -9, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_ShieldRipples 1', 'ren_ShieldRipplesDebug 1', 'ren_Ui 0',
        "UI_Lua import('/lua/ui/game/gamemain.lua').HideGameUI('on')" }, 'close' },
    { 'close', {}, 'close' }, { 'top', {}, 'top' }, { 'near', {}, 'near' }, { 'inside', {}, 'inside' },
    { 'half', { 'ren_ShieldRipplesStrength 0.5' }, 'close' },
    { 'double', { 'ren_ShieldRipplesStrength 2' }, 'close' },
    { 'off', { 'ren_ShieldRipples 0' }, 'close' },
}
