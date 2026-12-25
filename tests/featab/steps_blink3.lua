-- A single odd frame, looked for with every frame dumped: a damaged factory seen from close while the ground's
-- layers are switched off and on one at a time.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = { play = { 48, 1.1, 0, 0, 2 }, factory = { 8, 1.0, 0, 4, -8 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_HitMarks 1' }, 'play' },
    { 'firing', {}, 'play' }, { 'firing2', {}, 'play' }, { 'firing3', {}, 'play' },
    { 'factory', {}, 'factory' },
    { 'grass0', { 'ren_Grass 0' }, 'factory' },
    { 'carpet0', { 'ren_Grass 1', 'ren_GrassCarpet 0' }, 'factory' },
    { 'stones0', { 'ren_GrassCarpet 1', 'ren_GrassStones 0' }, 'factory' },
    { 'tess0', { 'ren_GrassStones 1', 'ren_TerrainTessellation 0' }, 'factory' },
    { 'interface0', { 'ren_TerrainTessellation 1', 'ren_GroundInterface 0' }, 'factory' },
    { 'late', { 'ren_GroundInterface 1', 'ren_HitMarksGrass 0' }, 'factory' },
    { 'still', { 'ren_HitMarksGrass 1' }, 'factory' }, { 'still2', {}, 'factory' },
    { 'end', {}, 'play' },
}
