-- Why automatic exposure brightens a bright map: off; on; on without the interface mask (ren_HdrUiExact 0); on capped at 1.
AB_PRESETS = {
    mid = { 32, 0.9, 0, 0, 0 },
    high = { 60, 0.95, 0, 0, 0 },
}
BASE = { 'ren_Hdr 1', 'ren_HdrCurve 2', 'ren_BloomWide 1', 'ren_CloudShadows 0', 'ren_HdrBloom 0', 'ren_HdrUiExact 1',
    'ren_HdrAutoMax 4' }
local function with(extra)
    local t = {}
    for _, v in ipairs(BASE) do table.insert(t, v) end
    for _, v in ipairs(extra) do table.insert(t, v) end
    return t
end
AB_STEPS = {
    { 'warm', with({ 'ren_HdrAutoExposure 0' }), 'mid' },
    { 'off_mid', with({ 'ren_HdrAutoExposure 0' }), 'mid' },
    { 'on_mid', with({ 'ren_HdrAutoExposure 1' }), 'mid' },
    { 'nomask_mid', with({ 'ren_HdrAutoExposure 1', 'ren_HdrUiExact 0' }), 'mid' },
    { 'cap1_mid', with({ 'ren_HdrAutoExposure 1', 'ren_HdrAutoMax 1' }), 'mid' },
    { 'off_high', with({ 'ren_HdrAutoExposure 0' }), 'high' },
    { 'on_high', with({ 'ren_HdrAutoExposure 1' }), 'high' },
}
