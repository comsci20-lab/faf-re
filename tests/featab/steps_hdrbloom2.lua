-- (2) HDR bloom thresholds in a firing battle on a bright map, from a player's height: automatic exposure off and on
-- with no bloom, then bloom 0.4 at thresholds 2, 4 and 8.
AB_PRESETS = {
    mid = { 32, 0.9, 0, 0, 0 },
}
BASE = { 'ren_Hdr 1', 'ren_HdrCurve 2', 'ren_BloomWide 1', 'ren_CloudShadows 0' }
local function with(extra)
    local t = {}
    for _, v in ipairs(BASE) do table.insert(t, v) end
    for _, v in ipairs(extra) do table.insert(t, v) end
    return t
end
AB_STEPS = {
    { 'warm', with({ 'ren_HdrBloom 0', 'ren_HdrAutoExposure 0' }), 'mid' },
    { 'noauto', with({ 'ren_HdrBloom 0', 'ren_HdrAutoExposure 0' }), 'mid' },
    { 'auto', with({ 'ren_HdrBloom 0', 'ren_HdrAutoExposure 1' }), 'mid' },
    { 't2', with({ 'ren_HdrBloom 0.4', 'ren_HdrBloomThreshold 2', 'ren_HdrAutoExposure 1' }), 'mid' },
    { 't4', with({ 'ren_HdrBloom 0.4', 'ren_HdrBloomThreshold 4', 'ren_HdrAutoExposure 1' }), 'mid' },
    { 't8', with({ 'ren_HdrBloom 0.4', 'ren_HdrBloomThreshold 8', 'ren_HdrAutoExposure 1' }), 'mid' },
}
