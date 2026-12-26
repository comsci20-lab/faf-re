-- UI half of the mesh LOD benchmark (tools/scenarios/1p-meshlod-*.yaml). Run with
-- SCFA_GPU_PROFILE=<frames> in the environment, so the log carries each render pass's CPU and GPU
-- time, and mesh-lod\capture.ps1 alongside for the screenshots.
--
-- Pauses the game once the packs are up, then for every scene (a pack at a zoom) runs every
-- setting in MeshLodSettings below. For each it logs "MESHLOD SHOT <scene>-<setting>"
-- (capture.ps1 saves the window there) and then holds "MESHLOD perf <scene>-<setting>" for four
-- seconds of "pass" lines. On an exe without a setting's switches the console just rejects them,
-- so that setting draws as the first one does.

-- Each setting: a name and the console commands that select it. The first is the reference the
-- others' screenshots are compared with. Every setting must set every switch any other one
-- changes, since they run in turn.
local MeshLodSettings = {
    { 'base', { 'ren_MeshBoneTexture 0', 'ren_MeshAutoLod 0', 'ren_GeometryDebug 0', 'ren_TerrainNearDetail 1', 'ren_TerrainFarDetail 1' } },
    { 'auto1', { 'ren_MeshBoneTexture 0', 'ren_MeshAutoLod 1', 'ren_GeometryDebug 0', 'ren_TerrainNearDetail 1', 'ren_TerrainFarDetail 1' } },
    { 'bones', { 'ren_MeshBoneTexture 1', 'ren_MeshAutoLod 0', 'ren_GeometryDebug 0', 'ren_TerrainNearDetail 1', 'ren_TerrainFarDetail 1' } },
    { 'bonesauto1', { 'ren_MeshBoneTexture 1', 'ren_MeshAutoLod 1', 'ren_GeometryDebug 0', 'ren_TerrainNearDetail 1', 'ren_TerrainFarDetail 1' } },
    { 'ground', { 'ren_MeshBoneTexture 0', 'ren_MeshAutoLod 0', 'ren_GeometryDebug 0', 'ren_TerrainNearDetail 2', 'ren_TerrainFarDetail 0.5' } },
    { 'debug', { 'ren_MeshBoneTexture 1', 'ren_MeshAutoLod 1', 'ren_GeometryDebug 1', 'ren_TerrainNearDetail 2', 'ren_TerrainFarDetail 0.5' } },
}

-- "/meshlodwrecks" on the command line runs these instead, with the game option MeshLodWrecks: wrecks dropped at
-- their blueprint's distance, then drawn for as long as they can be seen: with all their triangles,
-- then with fewer the smaller they are. Icons are hidden so the wrecks show.
if HasCommandLineArg('/meshlodwrecks') then
    MeshLodSettings = {
        { 'off', { 'ui_RenderIcons 0', 'ren_GeometryDebug 0', 'ren_WreckLod 0', 'ren_MeshAutoLodPixels 1' } },
        { 'full', { 'ui_RenderIcons 0', 'ren_GeometryDebug 0', 'ren_WreckLod 1', 'ren_MeshAutoLodPixels 0' } },
        { 'on', { 'ui_RenderIcons 0', 'ren_GeometryDebug 0', 'ren_WreckLod 1', 'ren_MeshAutoLodPixels 1' } },
        { 'debug', { 'ui_RenderIcons 0', 'ren_GeometryDebug 1', 'ren_WreckLod 1', 'ren_MeshAutoLodPixels 1' } },
        -- The panel's model count with the wrecks dropped, to see how many the switch draws.
        { 'debugoff', { 'ui_RenderIcons 0', 'ren_GeometryDebug 1', 'ren_WreckLod 0', 'ren_MeshAutoLodPixels 1' } },
    }
end

local BattleIds = {
    uel0201 = true, uel0202 = true, uel0303 = true, uel0106 = true, uel0103 = true, uel0111 = true, uel0205 = true,
    url0107 = true, url0202 = true, url0303 = true, url0106 = true, url0103 = true, url0111 = true, url0205 = true,
    ual0201 = true, ual0202 = true, ual0303 = true, ual0106 = true, ual0103 = true, ual0111 = true, ual0205 = true,
    xsl0201 = true, xsl0202 = true, xsl0303 = true, xsl0101 = true, xsl0103 = true, xsl0111 = true, xsl0205 = true,
}
local ExperimentalIds = {
    uel0401 = true, url0402 = true, ual0401 = true, xsl0401 = true, url0401 = true, xrl0403 = true,
}

local MeshLodOnFirstUpdate = OnFirstUpdate
function OnFirstUpdate()
    MeshLodOnFirstUpdate()

    ForkThread(function()
        -- The packs are up when the unit count stops growing.
        local packs = { battle = {}, base = {}, experimentals = {}, sea = {}, props = {} }
        local last, stable = -1, 0
        for _ = 1, 180 do
            WaitSeconds(1)
            UISelectionByCategory('ALLUNITS', false, false, false, false)
            local units = GetSelectedUnits() or {}
            local count = table.getn(units)
            if count == last and count > 1000 then
                stable = stable + 1
            else
                stable = 0
            end
            last = count
            if stable >= 4 then
                for _, unit in units do
                    local id = unit:GetUnitId()
                    if BattleIds[id] then
                        table.insert(packs.battle, unit)
                    elseif ExperimentalIds[id] then
                        table.insert(packs.experimentals, unit)
                    elseif id == 'ues0103' and HasCommandLineArg('/meshlodwrecks') then
                        table.insert(packs.sea, unit)
                    elseif id == 'uel0105' then
                        table.insert(packs.props, unit)
                    elseif id ~= 'uel0001' then
                        table.insert(packs.base, unit)
                    end
                end
                break
            end
        end
        SelectUnits(nil)
        LOG(string.format('MESHLOD battle %d, base %d, experimentals %d',
            table.getn(packs.battle), table.getn(packs.base), table.getn(packs.experimentals)))
        if table.getn(packs.battle) < 1000 or table.getn(packs.base) < 100 or table.getn(packs.experimentals) < 10 then
            LOG('MESHLOD DONE (units missing)')
            return
        end
        -- The UI stays up: hiding it races the pause and changes the world view's size, so
        -- screenshots from different runs would not line up.
        -- "/meshlodnopause" on the command line leaves the game running, for a look at moving models
        -- (with the game option MeshLodMove 1); screenshots of different settings then differ in time.
        if not HasCommandLineArg('/meshlodnopause') then
            SessionRequestPause()
        end
        -- The pause's screen glow darkens the world to 0.73: screenshots are of the game as played.
        ForkThread(function() WaitSeconds(1) import('/lua/ui/game/tabs.lua').HideScreenGlow() end)

        -- The median, so a stray unit of another kind elsewhere on the map doesn't move it.
        local function Centre(units)
            local xs, ys, zs = {}, {}, {}
            for _, unit in units do
                local p = unit:GetPosition()
                table.insert(xs, p[1])
                table.insert(ys, p[2])
                table.insert(zs, p[3])
            end
            table.sort(xs)
            table.sort(ys)
            table.sort(zs)
            local middle = math.floor((table.getn(xs) + 1) / 2)
            return Vector(xs[middle], ys[middle], zs[middle])
        end

        -- Frames drawn, counted by a control of our own, so a window's frame time can be read without
        -- the render profiler ("MESHLOD frames <scene>-<setting> <frames> <seconds>").
        local frameCount = 0
        local frameCounter = import('/lua/maui/group.lua').Group(GetFrame(0))
        import('/lua/maui/layouthelpers.lua').FillParent(frameCounter, GetFrame(0))
        frameCounter:DisableHitTest()
        frameCounter:SetNeedsFrameUpdate(true)
        frameCounter.OnFrame = function(self, delta)
            frameCount = frameCount + 1
        end

        local camera = GetCamera('WorldCamera')
        local scenes = {
            { 'battle-z30', packs.battle, 30 },
            { 'battle-z90', packs.battle, 90 },
            { 'battle-z160', packs.battle, 160 },
            { 'battle-z260', packs.battle, 260 },
            { 'battle-z450', packs.battle, 450 },
            { 'base-z50', packs.base, 50 },
            { 'base-z200', packs.base, 200 },
            { 'exp-z40', packs.experimentals, 40 },
            { 'exp-z140', packs.experimentals, 140 },
        }
        if HasCommandLineArg('/meshlodwrecks') then
            scenes = {
                { 'battle-z30', packs.battle, 30 },
                { 'battle-z90', packs.battle, 90 },
                { 'battle-z160', packs.battle, 160 },
                { 'battle-z260', packs.battle, 260 },
                { 'battle-z450', packs.battle, 450 },
                { 'battle-z900', packs.battle, 900 },
            }
            -- The topographic view, which batches its models on its own.
            table.insert(scenes, { 'topo-z260', packs.battle, 260 })
            if packs.sea[1] then
                table.insert(scenes, { 'sea-z150', packs.sea, 150 })
                table.insert(scenes, { 'sea-z300', packs.sea, 300 })
            end
            if packs.props[1] then
                table.insert(scenes, { 'props-z50', packs.props, 50 })
                table.insert(scenes, { 'props-z120', packs.props, 120 })
            end
        end
        local rounds = 2
        -- "/meshlodrounds 1" on the command line: one round, for a look at the pictures.
        local roundsArg = GetCommandLineArg('/meshlodrounds', 1)
        if roundsArg and tonumber(roundsArg[1]) then
            rounds = math.max(1, tonumber(roundsArg[1]))
        end
        -- "/meshlodwindow 0.4 1" on the command line: seconds to settle and to measure. Many rounds of short windows
        -- keep load from anything else on the machine apart from what a setting costs.
        local settle, measure = 2.5, 4
        local windowArg = GetCommandLineArg('/meshlodwindow', 2)
        if windowArg and tonumber(windowArg[1]) and tonumber(windowArg[2]) then
            settle, measure = tonumber(windowArg[1]), tonumber(windowArg[2])
        end
        -- "/meshlodscenes exp" on the command line runs only the scenes whose name begins with it.
        local only = GetCommandLineArg('/meshlodscenes', 1)
        if only and only[1] then
            local kept = {}
            for _, scene in scenes do
                if string.sub(scene[1], 1, string.len(only[1])) == only[1] then
                    table.insert(kept, scene)
                end
            end
            scenes = kept
        end

        -- "/meshlodcon ren_ModernLighting 1" on the command line: a console command to run first, so
        -- the scenes run under another setting of the renderer.
        local con = GetCommandLineArg('/meshlodcon', 2)
        if con and con[1] and con[2] then
            ConExecute(con[1] .. ' ' .. con[2])
            WaitSeconds(3)
        end

        -- "/meshlodrestart 60" on the command line: a process younger than 60 seconds here restarts the
        -- session after the scenes with the bone switch left on, and the scenes run again in the second
        -- session of the same process.
        local processAge = GetSystemTimeSeconds()
        local restartArg = GetCommandLineArg('/meshlodrestart', 1)
        LOG(string.format('MESHLOD process age %.0f s', processAge))

        -- "/meshlodsplit" on the command line: the split view, with the right half at 0.55 of the left's
        -- zoom, so one frame draws a model for two cameras that fade it differently.
        local camera2 = nil
        if HasCommandLineArg('/meshlodsplit') then
            import('/lua/ui/game/borders.lua').SplitMapGroup(true, true)
            WaitSeconds(2)
            camera = GetCamera('WorldCamera')
            camera2 = GetCamera('WorldCamera2')
            LOG('MESHLOD split view ' .. tostring(camera2 ~= nil))
        end

        for _, scene in scenes do
            import('/lua/ui/game/worldview.lua').viewLeft:SetCartographic(string.sub(scene[1], 1, 4) == 'topo')
            local settings = camera:SaveSettings()
            camera:SnapTo(Centre(scene[2]), { settings.Heading, settings.Pitch, 0 }, scene[3])
            if camera2 then
                camera2:SnapTo(Centre(scene[2]), { settings.Heading, settings.Pitch, 0 }, scene[3] * 0.55)
            end
            WaitSeconds(4)
            -- Two rounds through the settings, so load from anything else on the machine
            -- lands on every setting alike; screenshots in the first round only.
            for round = 1, rounds do
                for _, setting in MeshLodSettings do
                    for _, command in setting[2] do
                        ConExecute(command)
                    end
                    local tag = scene[1] .. '-' .. setting[1]
                    -- long enough for an effect a switch rebuilds
                    WaitSeconds(settle)
                    if round == 1 then
                        LOG('MESHLOD SHOT ' .. tag)
                        WaitSeconds(1)
                    end
                    LOG('MESHLOD perf ' .. tag)
                    local firstFrame, firstTime = frameCount, GetSystemTimeSeconds()
                    WaitSeconds(measure)
                    LOG(string.format('MESHLOD frames %s %d %.3f', tag, frameCount - firstFrame,
                        GetSystemTimeSeconds() - firstTime))
                    LOG('MESHLOD perf end')
                end
            end
        end
        LOG('MESHLOD perf end')
        for _, command in MeshLodSettings[1][2] do
            ConExecute(command)
        end
        if restartArg and tonumber(restartArg[1]) and processAge < tonumber(restartArg[1]) then
            ConExecute('ren_MeshBoneTexture 1')
            WaitSeconds(3)
            LOG('MESHLOD RESTART')
            RestartSession()
            return
        end
        LOG('MESHLOD DONE')
    end)
end
