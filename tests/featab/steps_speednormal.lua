-- The water simulation and the ring passes at the game's own speed (AB_NORMALSPEED): over a meadow without water in
-- view, over the sea, and from far out; simulation on and off.
AB_PRESETS = {
    meadow = { 45, 1.0, 0, 0, 2 },
    sea = { 120, 1.4, 0, -100, -60 },
    far = { 1600, 1.45, 0, -160, 166 },
}
AB_STEPS = {
    { 'warm', { 'range_RenderSelected true', 'ren_Grass 1', 'ren_Weather 0', 'ren_CloudShadows 0', 'WLD_GameSpeed 0' }, 'meadow' },
    { 'meadow', {}, 'meadow' },
    { 'meadow_nosim', { 'ren_WaterSim 0' }, 'meadow' },
    { 'sea', { 'ren_WaterSim 1' }, 'sea' },
    { 'sea_nosim', { 'ren_WaterSim 0' }, 'sea' },
    { 'far', { 'ren_WaterSim 1' }, 'far' },
    { 'meadow_noground', { 'ren_GroundInterface 0' }, 'meadow' },
}
