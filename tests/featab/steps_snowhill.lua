-- Lying snow on the tessellated hill at the player's start, from further and further away: the camera stays where the
-- game first put it (over the commander) and pulls back in steps, then the widest view with the ground's tessellation
-- off. The bare rock on the hillsides should keep its shape at every distance, with no triangles of bare ground
-- showing through the snow beside it.
AB_PRESETS = {
    h60 = { 60, 1.0, 0, 0, 0 },
    h110 = { 110, 1.0, 0, 0, 0 },
    h160 = { 160, 1.0, 0, 0, 0 },
    h220 = { 220, 1.0, 0, 0, 0 },
}
AB_STEPS = {
    { 'h60', { 'ren_TerrainTessellation 1' }, 'h60' },
    { 'h110', {}, 'h110' },
    { 'h160', {}, 'h160' },
    { 'h220', {}, 'h220' },
    { 'h160_flat', { 'ren_TerrainTessellation 0' }, 'h160' },
    { 'end', { 'ren_TerrainTessellation 1' }, 'h60' },
}
-- The presets are offsets from the rig's target: moved to where the camera starts, read once the world is up.
ForkThread(function()
    WaitSeconds(9)
    local camera = GetCamera('WorldCamera')
    local settings = camera and camera:SaveSettings()
    local focus = settings and settings.Focus
    if focus then
        LOG('FEATAB: first camera focus ' .. tostring(focus[1]) .. ' ' .. tostring(focus[3]))
        for _, preset in AB_PRESETS do
            preset[4] = focus[1] - AB_TX
            preset[5] = focus[3] - AB_TZ
        end
    else
        LOG('FEATAB: first camera focus not read')
    end
end)
