-- What the ring and order-line passes and the wide water result cost: each on and off (GPU profile on).
AB_PRESETS = {
    mid = { 45, 1.0, 0, 0, 2 },
    far = { 1600, 1.45, 0, -160, 166 },
}
AB_STEPS = {
    { 'warm', { 'range_RenderSelected true', 'ren_Grass 1', 'ren_Weather 0', 'ren_CloudShadows 0' }, 'mid' },
    { 'on', {}, 'mid' },
    { 'off', { 'ren_GroundInterface 0', 'ui_OrderLineStrong 0' }, 'mid' },
    { 'on2', { 'ren_GroundInterface 1', 'ui_OrderLineStrong 1' }, 'mid' },
    { 'far', {}, 'far' },
    { 'far_nosim', { 'ren_WaterSim 0' }, 'far' },
}
