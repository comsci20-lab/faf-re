-- The sky left out where the ground fills the view (ren_SkySimHidden 0) against always drawn (1), in a held game: the
-- pictures of a pair are the same, and only the cost differs. 'edge' and 'horizon' see the sky, so nothing is left out.
AB_PRESETS = {
    play = { 48, 1.1, 0, 0, 2 }, low = { 30, 0.6, 0, 0, 0 }, far = { 150, 1.3, 0, 0, 0 }, horizon = { 30, 0.15, 0, 0, 0 },
    edge_in = { 48, 1.1, 0, 0, -AB_TZ + 26 }, edge = { 48, 1.1, 0, 0, -AB_TZ + 8 },
}
AB_STEPS = {
    { 'warm', { 'ren_Weather 0', 'ren_HdrAutoExposure 0', 'ren_SkySimHidden 0' }, 'play' },
    { 'play_out', {}, 'play' }, { 'play_drawn', { 'ren_SkySimHidden 1' }, 'play' },
    { 'low_drawn', {}, 'low' }, { 'low_out', { 'ren_SkySimHidden 0' }, 'low' },
    { 'far_out', {}, 'far' }, { 'far_drawn', { 'ren_SkySimHidden 1' }, 'far' },
    { 'horizon_drawn', {}, 'horizon' }, { 'horizon_out', { 'ren_SkySimHidden 0' }, 'horizon' },
    { 'edge_in_out', {}, 'edge_in' }, { 'edge_in_drawn', { 'ren_SkySimHidden 1' }, 'edge_in' },
    { 'edge_drawn', {}, 'edge' }, { 'edge_out', { 'ren_SkySimHidden 0' }, 'edge' },
    { 'play_a0', {}, 'play' }, { 'play_a1', { 'ren_SkySimHidden 1' }, 'play' }, { 'play_b0', { 'ren_SkySimHidden 0' }, 'play' },
    { 'play_b1', { 'ren_SkySimHidden 1' }, 'play' }, { 'play_c0', { 'ren_SkySimHidden 0' }, 'play' },
}
