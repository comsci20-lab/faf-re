-- Explosions on dark ground: the lights none (run_flash154.ps1).
AB_PRESETS = { near = { 30, 0.9, 0, 3, 5 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_WreckGlow 0', 'ren_DynLights 0' }, 'near' },
    { 'after', {}, 'near' },
}
