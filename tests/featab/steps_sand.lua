-- Desert cliffs and sand ripples: which switch makes the thin yellow glints.
AB_PRESETS = {
    play = { 38, 1.0, 0, 0, 0 },
    low = { 14, 0.6, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_CloudShadows 0', 'ren_Weather 0', 'ren_Grass 0' }, 'play' },
    { 'base', {}, 'play' },
    { 'low', {}, 'low' },
    { 'sharpen0', { 'ren_Sharpen 0' }, 'play' },
    { 'exposure0', { 'ren_HdrAutoExposure 0' }, 'play' },
    { 'grade0', { 'ren_Grade 0' }, 'play' },
    { 'ao0', { 'ren_Ao 0' }, 'play' },
    { 'modern0', { 'ren_ModernLighting 0' }, 'play' },
    { 'hdr0', { 'ren_Hdr 0' }, 'play' },
}
