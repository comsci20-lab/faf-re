-- GPU cost of the ground round wrecks (ren_WreckGround), with eight wrecks in view.
if AB_TX == 150 then AB_TY = 0.5 end
AB_PRESETS = {
    near = { 30, 0.9, 0, 3, 5 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_WreckGlow 1' }, 'near' },
    { 'hot', {}, 'near' }, { 'cold', {}, 'near' }, { 'off', { 'ren_WreckGround 0' }, 'near' },
    { 'cold2', { 'ren_WreckGround 1' }, 'near' }, { 'off2', { 'ren_WreckGround 0' }, 'near' },
}
