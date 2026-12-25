-- The wreck glow and the ground depth from the saved Ultra profile alone: no switch is set here.
if AB_TX == 150 then AB_TY = 0.5 end -- the desert view: the sand's own height
AB_PRESETS = {
    near = { 30, 0.9, 0, 3, 5 },
}
AB_STEPS = { { 'warm', {}, 'near' }, { 'a', {}, 'near' }, { 'b', {}, 'near' } }
