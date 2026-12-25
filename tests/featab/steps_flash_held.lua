-- Explosions on dark ground: the lights held (run_flash154.ps1).
AB_PRESETS = { near = { 30, 0.9, 0, 3, 5 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_WreckGlow 0', 'ren_DynLights 3','ren_DynLightsRelative 0.8' }, 'near' },
    { 'after', {}, 'near' },
}
