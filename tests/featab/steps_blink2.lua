-- Whole frames going black, looked for with a dump every 100 ms: the 'shelling' scene, then very close views on the
-- factory that stands on the marks and on a mark.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = { play = { 48, 1.1, 0, 0, 2 }, mark = { 5, 1.1, 0, 0, 2 }, factory = { 8, 1.0, 0, 4, -8 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_HitMarks 1' }, 'play' },
    { 'firing', {}, 'play' }, { 'firing2', {}, 'play' }, { 'firing3', {}, 'play' }, { 'firing4', {}, 'play' },
    { 'firing5', {}, 'play' }, { 'quiet', {}, 'play' }, { 'quiet2', {}, 'play' },
    { 'factory', {}, 'factory' }, { 'factory2', {}, 'factory' }, { 'mark', {}, 'mark' }, { 'mark2', {}, 'mark' },
    { 'end', {}, 'play' },
}
