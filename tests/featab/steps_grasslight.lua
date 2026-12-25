-- Grass under a dynamic light (ren_DynLights): scene 'lights', the view on the firing defences, the tufts drawn
-- magenta (ren_GrassDebug) so they can be counted: lights off, on, several times as strong on the ground, off again,
-- then the same once more drawn normally.
AB_PRESETS = { guns = { 26, 0.8, 0, 0, -8 }, close = { 14, 0.8, 0, 0, -8 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1', 'ren_DynLights 3', 'ren_DynLightsLog 30' }, 'close' },
    { 'dbg_off', { 'ren_GrassDebug 1', 'ren_DynLights 0' }, 'close' },
    { 'dbg_on', { 'ren_DynLights 3' }, 'close' },
    { 'dbg_strong', { 'ren_DynLightsGround 12', 'ren_DynLightsRelative 4' }, 'close' },
    { 'dbg_off2', { 'ren_DynLights 0' }, 'close' },
    { 'off', { 'ren_GrassDebug 0' }, 'close' },
    { 'strong', { 'ren_DynLights 3' }, 'close' },
    { 'on', { 'ren_DynLightsGround 2', 'ren_DynLightsRelative 0.8' }, 'close' },
    { 'end', { 'ren_DynLightsLog 0' }, 'guns' },
}
