-- What covers a mark with a clean patch: the 'shelling' scene, then the ground's layers switched off one at a time in
-- the close view.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = { play = { 48, 1.1, 0, 0, 2 }, close = { 14, 0.8, 0, 2, 0 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_HitMarks 1' }, 'play' },
    { 'firing', {}, 'play' }, { 'firing2', {}, 'play' }, { 'firing3', {}, 'play' }, { 'firing4', {}, 'play' },
    { 'firing5', {}, 'play' }, { 'quiet', {}, 'play' }, { 'quiet2', {}, 'play' },
    { 'close', {}, 'close' },
    { 'grass0', { 'ren_Grass 0' }, 'close' },
    { 'carpet0', { 'ren_Grass 1', 'ren_GrassCarpet 0' }, 'close' },
    { 'stones0', { 'ren_GrassCarpet 1', 'ren_GrassStones 0' }, 'close' },
    { 'tess0', { 'ren_GrassStones 1', 'ren_TerrainTessellation 0' }, 'close' },
    { 'interface0', { 'ren_TerrainTessellation 1', 'ren_GroundInterface 0' }, 'close' },
    { 'late', { 'ren_GroundInterface 1', 'ren_HitMarksGrass 0' }, 'close' },
    { 'end', { 'ren_HitMarksGrass 1' }, 'close' },
}
