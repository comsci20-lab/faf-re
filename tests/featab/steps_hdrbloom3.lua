-- (3) HDR bloom in a firing battle on an ordinary map with no weather: off, then 0.4 at thresholds 2 and 4, then 0.8 at 2.
AB_PRESETS = {
    mid = { 32, 0.9, 0, 0, 0 },
    close = { 18, 0.8, 0, 0, 0 },
}
BASE = { 'ren_Hdr 1', 'ren_HdrCurve 2', 'ren_BloomWide 1', 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_HdrAutoExposure 1' }
local function with(extra)
    local t = {}
    for _, v in ipairs(BASE) do table.insert(t, v) end
    for _, v in ipairs(extra) do table.insert(t, v) end
    return t
end
AB_STEPS = {
    { 'warm', with({ 'ren_HdrBloom 0' }), 'close' },
    { 'b0', with({ 'ren_HdrBloom 0' }), 'close' },
    { 't2', with({ 'ren_HdrBloom 0.4', 'ren_HdrBloomThreshold 2' }), 'close' },
    { 't4', with({ 'ren_HdrBloom 0.4', 'ren_HdrBloomThreshold 4' }), 'close' },
    { 's8t2', with({ 'ren_HdrBloom 0.8', 'ren_HdrBloomThreshold 2' }), 'close' },
    { 'b0b', with({ 'ren_HdrBloom 0' }), 'close' },
}
