-- HDR bloom (ren_HdrBloom: the light above white spread before the tone curve) in a firing battle: off, the default
-- 0.6 and 1.2, from a player's height and closer; HDR and the wide bloom on.
AB_PRESETS = {
    mid = { 32, 0.9, 0, 0, 0 },
    close = { 18, 0.8, 0, 0, 0 },
}
BASE = { 'ren_Hdr 1', 'ren_HdrCurve 2', 'ren_BloomWide 1', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1' }
local function with(extra)
    local t = {}
    for _, v in ipairs(BASE) do table.insert(t, v) end
    for _, v in ipairs(extra) do table.insert(t, v) end
    return t
end
AB_STEPS = {
    { 'warm', with({ 'ren_HdrBloom 0' }), 'mid' },
    { 'b0_mid', with({ 'ren_HdrBloom 0' }), 'mid' },
    { 'b0_close', {}, 'close' },
    { 'b06_close', with({ 'ren_HdrBloom 0.6' }), 'close' },
    { 'b06_mid', {}, 'mid' },
    { 'b12_mid', with({ 'ren_HdrBloom 1.2' }), 'mid' },
    { 'b12_close', {}, 'close' },
}
