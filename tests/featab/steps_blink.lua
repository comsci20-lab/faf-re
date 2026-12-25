-- Whole frames going black: the 'shelling' scene, then very close views held long (a dump a second) on a mark, on the
-- factory that stands on the marks and on the guns, and the passes that could cause it switched off one at a time.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = {
    play = { 48, 1.1, 0, 0, 2 },
    mark = { 5, 1.1, 0, 0, 2 },
    factory = { 8, 1.0, 0, 4, -8 },
    guns = { 8, 1.0, 0, 0, 34 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_HitMarks 1' }, 'play' },
    { 'firing', {}, 'play' }, { 'firing2', {}, 'play' }, { 'firing3', {}, 'play' }, { 'firing4', {}, 'play' },
    { 'firing5', {}, 'play' }, { 'quiet', {}, 'play' }, { 'quiet2', {}, 'play' },
    { 'mark', {}, 'mark' }, { 'mark2', {}, 'mark' },
    { 'factory', {}, 'factory' }, { 'factory2', {}, 'factory' },
    { 'guns', {}, 'guns' }, { 'guns2', {}, 'guns' },
    { 'f_marks0', { 'ren_HitMarks 0' }, 'factory' },
    { 'f_taa0', { 'ren_HitMarks 1', 'ren_Taa 0' }, 'factory' },
    { 'f_toe0', { 'ren_Taa 1', 'ren_HdrFilmToe 0' }, 'factory' },
    { 'f_auto1', { 'ren_HdrFilmToe 1', 'ren_HdrAutoExposure 1' }, 'factory' },
    { 'f_bloom0', { 'ren_HdrAutoExposure 0', 'ren_HdrBloom 0' }, 'factory' },
    { 'end', {}, 'factory' },
}
