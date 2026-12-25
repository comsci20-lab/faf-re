-- Split screen: far water in one half, close water in the other, then the other way round.
AB_PRESETS = {
    far = { 900, 1.4, 0, 200, 200 },
    close = { 40, 0.8, 0, 0, 60 },
}
-- (the split makes the cameras anew, so both are looked up by name each time and the preset stays the same)
local function Aim(camera, x, z, zoom, pitch)
    return string.format("UI_Lua GetCamera('%s'):SnapTo({ %s, 17.5, %s }, { 0, %s, 0 }, %s)", camera, x, z, pitch, zoom)
end
local function Far(camera) return Aim(camera, AB_TX + 200, AB_TZ + 200, 900, 1.4) end
local function Close(camera) return Aim(camera, AB_TX, AB_TZ + 60, 40, 0.8) end
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_WaterSim 1', 'ren_HdrAutoExposure 0' }, 'far' },
    { 'one_far', {}, 'far' },
    { 'one_close', {}, 'close' },
    { 'split', { "UI_Lua import('/lua/ui/game/borders.lua').SplitMapGroup(true, true)" }, 'close' },
    { 'close_far', { Close('WorldCamera'), Far('WorldCamera2') }, 'close' },
    { 'far_close', { Far('WorldCamera'), Close('WorldCamera2') }, 'close' },
}
