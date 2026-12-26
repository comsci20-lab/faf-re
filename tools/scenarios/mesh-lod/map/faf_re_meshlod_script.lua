-- faf_re_meshlod: sim half of the mesh LOD benchmark (tools/scenarios/1p-meshlod-*.yaml).
-- Three packs, pinned so they stay put: 8000 land units of 28 kinds from all four factions two
-- units apart (a large battle), 600 buildings of 16 kinds ten apart (a base), and 48
-- experimentals of 6 kinds sixteen apart (the largest models in the game).
-- With the game option MeshLodMove 1 (a scenario's gameOptions) the experimentals and every
-- eighth battle unit walk a patrol instead, for runs that look at animated models. MeshLodWrecks 1
-- kills every seventh battle unit (a larger number N every Nth), and MeshLodMix 1 adds aircraft and ships to the battle's kinds.

local ScenarioUtils = import('/lua/sim/ScenarioUtilities.lua')

local BattleUnits = {
    'uel0201', 'uel0202', 'uel0303', 'uel0106', 'uel0103', 'uel0111', 'uel0205',
    'url0107', 'url0202', 'url0303', 'url0106', 'url0103', 'url0111', 'url0205',
    'ual0201', 'ual0202', 'ual0303', 'ual0106', 'ual0103', 'ual0111', 'ual0205',
    'xsl0201', 'xsl0202', 'xsl0303', 'xsl0101', 'xsl0103', 'xsl0111', 'xsl0205',
}
local BaseUnits = {
    'ueb0101', 'ueb1101', 'ueb2101', 'ueb1301',
    'urb0101', 'urb1101', 'urb2101', 'urb1301',
    'uab0101', 'uab1101', 'uab2101', 'uab1301',
    'xsb0101', 'xsb1101', 'xsb2101', 'xsb1301',
}
-- Game option MeshLodMix 1 adds these to the battle's kinds: aircraft (standing on the ground) and
-- ships (placed on the land with the rest), so their models are drawn among the land units.
local MixUnits = {
    'uea0102', 'uea0103', 'uea0203', 'uea0104', 'ura0102', 'ura0203', 'uaa0102', 'uaa0203', 'xsa0102', 'xsa0203',
    'ues0103', 'ues0201', 'urs0103', 'urs0201', 'uas0103', 'uas0201', 'xss0103', 'xss0201',
}
local Experimentals = { 'uel0401', 'url0402', 'ual0401', 'xsl0401', 'url0401', 'xrl0403' }

local function IsLand(x, z)
    if x < 64 or z < 64 or x > 960 or z > 960 then
        return false
    end
    return GetTerrainHeight(x, z) >= GetSurfaceHeight(x, z)
end

-- The share of sample points within `radius` of (x, z) that are land.
local function LandShare(x, z, radius)
    local land, total = 0, 0
    for i = 0, 15 do
        local a = i * math.pi / 8
        for _, r in { radius / 3, radius * 2 / 3, radius } do
            total = total + 1
            if IsLand(x + math.cos(a) * r, z + math.sin(a) * r) then
                land = land + 1
            end
        end
    end
    return land / total
end

-- The spot with the most land around it, at least minDistance from every point in `avoid`.
local function FindSpot(radius, avoid, minDistance)
    local bestX, bestZ, bestShare = nil, nil, -1
    for x = 96, 928, 16 do
        for z = 96, 928, 16 do
            local clear = IsLand(x, z)
            for _, p in avoid do
                if clear and VDist2(x, z, p[1], p[2]) < minDistance then
                    clear = false
                end
            end
            if clear then
                local share = LandShare(x, z, radius)
                if share > bestShare then
                    bestX, bestZ, bestShare = x, z, share
                end
            end
        end
    end
    return bestX, bestZ, bestShare
end

local function SpawnGrid(army, blueprints, count, columns, spacing, cx, cz, walkEvery, killEvery)
    local half = (columns - 1) * spacing / 2
    local spawned = 0
    local walkers = {}
    local victims = {}
    for i = 0, count - 1 do
        local x = cx - half + math.mod(i, columns) * spacing
        local z = cz - half + math.floor(i / columns) * spacing
        -- Kinds run along the diagonal, so any part of the pack holds all of them.
        local kind = math.mod(math.mod(i, columns) + math.floor(i / columns) * 5, table.getn(blueprints)) + 1
        local ok, unit = pcall(CreateUnitHPR, blueprints[kind], army, x, GetTerrainHeight(x, z), z, 0, 0, 0)
        if ok and unit then
            unit:SetCollisionShape('None')
            if walkEvery and math.mod(i, walkEvery) == 0 then
                table.insert(walkers, unit)
            elseif killEvery and math.mod(i, killEvery) == killEvery - 1 then
                unit:SetImmobile(true)
                table.insert(victims, unit)
            else
                unit:SetImmobile(true)
            end
            spawned = spawned + 1
        end
        if math.mod(i, 500) == 499 then
            WaitTicks(1)
        end
    end
    -- Killed once all are placed, so their wrecks lie among the living units.
    for _, unit in victims do
        if not unit.Dead then
            unit:Kill()
        end
    end
    if table.getn(walkers) > 0 then
        IssuePatrol(walkers, { cx - half, GetTerrainHeight(cx - half, cz), cz })
        IssuePatrol(walkers, { cx + half, GetTerrainHeight(cx + half, cz), cz })
    end
    return spawned
end

-- With MeshLodWrecks: 200 wrecks of land units and ships on the sea bed round a frigate, and 200 of the small
-- wreckage props maps place round an engineer. The two units show the UI hook where to look.
local function PlaceWrecks(army, avoid)
    local bestX, bestZ, best = nil, nil, 0
    for x = 96, 928, 16 do
        for z = 96, 928, 16 do
            local wet = 1 - LandShare(x, z, 40)
            if not IsLand(x, z) and wet > best then
                bestX, bestZ, best = x, z, wet
            end
        end
    end
    local function Grid(cx, cz, place)
        for i = 0, 199 do
            local x, z = cx - 28 + math.mod(i, 20) * 3, cz - 14 + math.floor(i / 20) * 3
            place(i, { x, GetTerrainHeight(x, z), z })
        end
    end
    if bestX then
        local CreateWreckage = import('/lua/wreckage.lua').CreateWreckage
        local kinds = { 'uel0201', 'url0107', 'ues0103', 'uel0303' }
        Grid(bestX, bestZ, function(i, position)
            local bp = __blueprints[kinds[math.mod(i, 4) + 1]]
            CreateWreckage(bp, position, { 0, 0, 0, 1 }, 10, 10, 1)
        end)
        CreateUnitHPR('ues0103', army, bestX, GetSurfaceHeight(bestX, bestZ), bestZ, 0, 0, 0):SetImmobile(true)
    end
    local px, pz = FindSpot(30, avoid, 160)
    if px then
        Grid(px, pz, function(i, position)
            CreateProp(position, string.format('/env/Wreckage/props/Generic/Wreckage0%d_prop.bp', math.mod(i, 8) + 1))
        end)
        CreateUnitHPR('uel0105', army, px, GetTerrainHeight(px, pz), pz, 0, 0, 0):SetImmobile(true)
    end
    LOG(string.format('MESHLOD wrecks on the sea bed at (%s, %s) water %.2f, wreckage props at (%s, %s)',
        tostring(bestX), tostring(bestZ), best, tostring(px), tostring(pz)))
end

function OnPopulate(scenario)
    ScenarioUtils.InitializeArmies()
end

function OnStart(self)
    ForkThread(function()
        SetArmyUnitCap(1, 10000)
        local army = ArmyBrains[1].Name
        local bx, bz, bShare = FindSpot(90, {}, 0)
        local sx, sz, sShare = FindSpot(120, { { bx, bz } }, 260)
        local ex, ez, eShare = FindSpot(60, { { bx, bz }, { sx, sz } }, 200)
        if bx == nil or sx == nil or ex == nil then
            LOG('MESHLOD no room for the packs')
            return
        end
        local move = tostring(ScenarioInfo.Options.MeshLodMove) == '1'
        -- Game option MeshLodWrecks: 1 kills every seventh battle unit where it stands, N above 1 every Nth.
        local wrecks = tonumber(ScenarioInfo.Options.MeshLodWrecks) or 0
        if wrecks == 1 then
            wrecks = 7
        end
        local battleKinds = BattleUnits
        if tostring(ScenarioInfo.Options.MeshLodMix) == '1' then
            battleKinds = table.copy(BattleUnits)
            for _, kind in MixUnits do
                table.insert(battleKinds, kind)
            end
        end
        local battle = SpawnGrid(army, battleKinds, 8000, 90, 2, bx, bz, move and 8 or nil, wrecks > 1 and wrecks or nil)
        local base = SpawnGrid(army, BaseUnits, 600, 25, 10, sx, sz)
        local experimentals = SpawnGrid(army, Experimentals, 48, 8, 16, ex, ez, move and 1 or nil)
        if wrecks > 1 then
            PlaceWrecks(army, { { bx, bz }, { sx, sz }, { ex, ez } })
        end
        LOG(string.format(
            'MESHLOD spawned battle %d at (%.0f, %.0f) land %.2f, base %d at (%.0f, %.0f) land %.2f, experimentals %d at (%.0f, %.0f) land %.2f',
            battle, bx, bz, bShare, base, sx, sz, sShare, experimentals, ex, ez, eShare))
    end)
end
