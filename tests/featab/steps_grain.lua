-- Ground that reads as black and white grain at play height: which switch makes it.
AB_PRESETS = {
    play = { 34, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_CloudShadows 0', 'ren_Weather 0' }, 'play' },
    { 'base', {}, 'play' },
    { 'sharpen0', { 'ren_Sharpen 0' }, 'play' },
    { 'grade0', { 'ren_Grade 0' }, 'play' },
    { 'tess0', { 'ren_TerrainTessellation 0' }, 'play' },
    { 'exposure0', { 'ren_HdrAutoExposure 0' }, 'play' },
    { 'modern0', { 'ren_ModernLighting 0' }, 'play' },
    { 'hdr0', { 'ren_Hdr 0' }, 'play' },
    { 'ao0', { 'ren_AmbientOcclusion 0' }, 'play' },
    { 'aniso1', { 'ren_TextureAnisotropy 1' }, 'play' },
}
