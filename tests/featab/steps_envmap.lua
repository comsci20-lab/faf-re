-- A map's environment file and the Lua calls (docs/modding/MAP_ENVIRONMENT.md), on a map that has such a file: the
-- player's own settings first, then what the map asks, then the interface's and the sim's calls laid over it and back,
-- and a table with a wrong value, which the log should name while the rest of it is used.
AB_PRESETS = {
    close = { 40, 0.9, 0, 0, 0 },
    far = { 200, 1.0, 0, 0, 0 },
}
local kNow = "UI_Lua LOG('ENVNOW ' .. repr(GetEnvironment()))"
AB_STEPS = {
    { 'player_own', { 'ren_DayNight 0', 'ren_Weather 0', 'ren_MapEnvironment 0', 'ren_WeatherRampSeconds 4' },
      'close' },
    { 'from_map', { 'ren_DayNight 1', 'ren_Weather 4', 'ren_MapEnvironment 1', kNow }, 'close' },
    { 'from_map_far', { kNow }, 'far' },
    { 'ui_night', { "UI_Lua SetEnvironment({ time = { cycle = false, hour = 23 }, weather = { kind = 'clear' } })" },
      'close' },
    { 'ui_night_read', { kNow }, 'close' },
    { 'ui_reset', { 'UI_Lua ResetEnvironment()' }, 'close' },
    { 'sim_sunset', { "SimLua SetEnvironment({ time = { cycle = false, hour = 19 }, weather = { kind = 'snow' }, "
        .. "fog = { density = 3 } })" }, 'close' },
    { 'sim_sunset_read', { kNow }, 'close' },
    { 'sim_reset', { 'SimLua ResetEnvironment()' }, 'close' },
    { 'wrong_value', { "UI_Lua SetEnvironment({ time = { hour = 'late', cycle = false }, wether = {} })", kNow },
      'close' },
    { 'end', { 'UI_Lua ResetEnvironment()', 'ren_DayNight 0', 'ren_Weather 0', 'ren_WeatherRampSeconds 60' },
      'close' },
}
