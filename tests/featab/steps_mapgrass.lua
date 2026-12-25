-- Where grass grows on a map that brings its own ground textures: the play view, a high one, and the high one in
-- the grass's debug colours; the log's 'Grass:' line names what each layer counted for.
AB_PRESETS = { play = { 48, 1.1, 0, 0, 2 }, high = { 170, 1.3, 0, 0, 0 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 1', 'ren_Grass 1' }, 'play' },
    { 'play', {}, 'play' }, { 'high', {}, 'high' }, { 'debug', { 'ren_GrassDebug 1' }, 'high' },
    { 'end', { 'ren_GrassDebug 0' }, 'play' },
}
