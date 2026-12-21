-- Modern lighting on a renderer where its effects may compile in the background (Direct3D 11): switched on first, the
-- steps wait, then modern against classic at a player's height.
AB_PRESETS = {
    mid = { 32, 0.9, 0, 0, 0 },
}
AB_STEPS = {
    { 'compile1', { 'ren_ModernLighting 1', 'ren_CloudShadows 0' }, 'mid' },
    { 'compile2', {}, 'mid' },
    { 'compile3', {}, 'mid' },
    { 'compile4', {}, 'mid' },
    { 'compile5', {}, 'mid' },
    { 'compile6', {}, 'mid' },
    { 'modern_mid', {}, 'mid' },
    { 'classic_mid', { 'ren_ModernLighting 0' }, 'mid' },
    { 'classic_mid2', {}, 'mid' },
    { 'modern_mid2', { 'ren_ModernLighting 1' }, 'mid' },
}
