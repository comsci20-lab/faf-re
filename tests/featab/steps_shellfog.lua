-- Marks and fog of war: the enemy shells ground the player's army does not see (scene 'shellfog', run with the
-- player's army in focus). No mark may show until a tank of the player's arrives at 40 s; then only new hits do.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = { play = { 48, 1.1, 0, 0, 2 } }
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_CloudShadows 0', 'ren_HdrAutoExposure 0', 'ren_HitMarks 1' }, 'play' },
    { 'unseen', {}, 'play' }, { 'unseen2', {}, 'play' }, { 'unseen3', {}, 'play' },
    { 'seen', {}, 'play' }, { 'seen2', {}, 'play' }, { 'seen3', {}, 'play' }, { 'after', {}, 'play' },
    { 'observer', { 'SetFocusArmy -1' }, 'play' },
    { 'end', {}, 'play' },
}
