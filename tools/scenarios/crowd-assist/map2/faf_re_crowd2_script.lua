-- faf_re_crowd2: second crowd pathing test (tools/scenarios/1p-crowd-assist2.yaml). Like faf_re_crowd, the script
-- orders everything, so its replay plays the same test under any pathing switch.
--
-- Phase 1 (factory, 40 s): a T1 land factory builds T1 tanks; 60 T1 engineers 50 units away assist it (IssueGuard on the
-- factory: the repair target is the unit inside it). Each second logs how many are working.
-- Phase 2 (formation, 90 s: a formation moves at its slowest unit's pace and takes most of a minute to arrive): 120 T1 tanks get a formation move (IssueFormMove, as a right-click group order) to one point
-- 60 units away. Each second logs how many still move and how many are near the point.
-- Phase 3 (detour): a tank stands 3 cells from its goal with a 41-cell wall line between them, open at both ends.
-- Logs when it arrives (within 2 cells of the goal) or that it did not.
-- Lines: "CROWD2 <phase> t=<s> ...", "CROWD2 <phase> RESULT ...", "CROWD2 DONE".

local ScenarioUtils = import('/lua/sim/ScenarioUtilities.lua')

local Factory = 'ueb0101'
local Engineer = 'uel0105'
local Tank = 'uel0201'
local Wall = 'ueb5101'
local LandRadius = 90

local function IsLand(x, z)
    if x < 64 or z < 64 or x > 960 or z > 960 then
        return false
    end
    return GetTerrainHeight(x, z) >= GetSurfaceHeight(x, z)
end

local function IsOpenLand(x, z)
    if not IsLand(x, z) then
        return false
    end
    for i = 0, 15 do
        local a = i * math.pi / 8
        for _, r in { LandRadius / 3, LandRadius * 2 / 3, LandRadius } do
            if not IsLand(x + math.cos(a) * r, z + math.sin(a) * r) then
                return false
            end
        end
    end
    return true
end

local function FindSpot(sx, sz)
    for r = 60, 480, 8 do
        for i = 0, 31 do
            local a = i * math.pi / 16
            local x, z = sx + math.cos(a) * r, sz + math.sin(a) * r
            if IsOpenLand(x, z) then
                return x, z
            end
        end
    end
    return nil
end

local function Grid(army, id, count, cx, cz, spacing)
    local units = {}
    local columns = math.ceil(math.sqrt(count))
    local half = (columns - 1) * spacing / 2
    for i = 0, count - 1 do
        local x = cx - half + math.mod(i, columns) * spacing
        local z = cz - half + math.floor(i / columns) * spacing
        table.insert(units, CreateUnitHPR(id, army, x, GetTerrainHeight(x, z), z, 0, 0, 0))
    end
    return units
end

local function Alive(units)
    local out = {}
    for _, u in units do
        if not u:IsDead() then
            table.insert(out, u)
        end
    end
    return out
end

local function FactoryPhase(army, cx, cz)
    local factory = CreateUnitHPR(Factory, army, cx, GetTerrainHeight(cx, cz), cz, 0, 0, 0)
    -- More than it can finish in the phase, so there is work to assist from start to end.
    IssueBuildFactory({ factory }, 'uel0201', 500)
    WaitTicks(20)
    local engineers = Grid(army, Engineer, 60, cx - 50, cz, 2)
    IssueGuard(engineers, factory)
    LOG('CROWD2 factory START engineers=60')
    local half, most = -1, -1
    for t = 1, 40 do
        WaitTicks(10)
        local working, moving = 0, 0
        for _, e in Alive(engineers) do
            if e:IsUnitState('Repairing') or e:IsUnitState('Building') or e:IsUnitState('Guarding') and e:GetFocusUnit() then
                working = working + 1
            elseif e:IsUnitState('Moving') then
                moving = moving + 1
            end
        end
        if half < 0 and working * 2 >= 60 then half = t end
        if most < 0 and working * 10 >= 60 * 9 then most = t end
        LOG(string.format('CROWD2 factory t=%d working=%d moving=%d', t, working, moving))
    end
    local working = 0
    for _, e in Alive(engineers) do
        if e:GetFocusUnit() then working = working + 1 end
    end
    local built = 0
    for _, u in ArmyBrains[1]:GetListOfUnits(categories.uel0201, false) do
        if not u:IsDead() and u:GetFractionComplete() >= 1 then built = built + 1 end
    end
    LOG(string.format('CROWD2 factory RESULT half=%d most=%d final=%d built=%d', half, most, working, built))
    for _, u in ArmyBrains[1]:GetListOfUnits(categories.uel0201, false) do
        if not u:IsDead() then u:Destroy() end
    end
    for _, e in Alive(engineers) do e:Destroy() end
    if not factory:IsDead() then factory:Destroy() end
end

local function FormationPhase(army, cx, cz)
    local tanks = Grid(army, Tank, 120, cx - 60, cz, 2)
    IssueFormMove(tanks, { cx, GetTerrainHeight(cx, cz), cz }, 'AttackFormation', 0)
    LOG('CROWD2 formation START tanks=120')
    -- circling: near the point and moved more than 0.3 in the last second (the Moving state alone stays set while a
    -- formation waits for its slowest unit).
    local settled = -1
    local moving, near, jammed, circling = 0, 0, 0, 0
    local last = {}
    for t = 1, 90 do
        WaitTicks(10)
        moving, near, jammed, circling = 0, 0, 0, 0
        for i, u in tanks do
            if not u:IsDead() then
                local p = u:GetPosition()
                local isNear = VDist2(p[1], p[3], cx, cz) < 20
                local isMoving = u:IsUnitState('Moving')
                local moved = last[i] and VDist2(p[1], p[3], last[i][1], last[i][2]) or 0
                last[i] = { p[1], p[3] }
                if isMoving then moving = moving + 1 end
                if isNear then near = near + 1 end
                if isNear and isMoving then jammed = jammed + 1 end
                if isNear and moved > 0.3 then circling = circling + 1 end
            end
        end
        if settled < 0 and moving == 0 then settled = t end
        LOG(string.format('CROWD2 formation t=%d moving=%d near=%d jammed=%d circling=%d', t, moving, near, jammed,
            circling))
    end
    LOG(string.format('CROWD2 formation RESULT settled=%d stillmoving=%d near=%d jammed=%d circling=%d', settled, moving,
        near, jammed, circling))
    for _, u in Alive(tanks) do u:Destroy() end
end

local function DetourPhase(army, cx, cz)
    -- A wall line along x = cx, from cz - 20 to cz + 20; the tank west of it, its goal 3 cells east.
    local walls = {}
    for dz = -20, 20 do
        table.insert(walls, CreateUnitHPR(Wall, army, cx + 0.5, GetTerrainHeight(cx, cz + dz), cz + dz + 0.5, 0, 0, 0))
    end
    WaitTicks(5)
    local tank = CreateUnitHPR(Tank, army, cx - 1.5, GetTerrainHeight(cx - 1.5, cz), cz + 0.5, 0, 0, 0)
    local gx, gz = cx + 2.5, cz + 0.5
    IssueMove({ tank }, { gx, GetTerrainHeight(gx, gz), gz })
    LOG('CROWD2 detour START')
    local arrived = -1
    for t = 1, 30 do
        WaitTicks(10)
        if tank:IsDead() then break end
        local p = tank:GetPosition()
        if arrived < 0 and VDist2(p[1], p[3], gx, gz) < 2 then arrived = t end
    end
    local p = tank:GetPosition()
    LOG(string.format('CROWD2 detour RESULT arrived=%d distance=%.1f moving=%s', arrived,
        VDist2(p[1], p[3], gx, gz), tostring(tank:IsUnitState('Moving'))))
    tank:Destroy()
    for _, w in walls do
        if not w:IsDead() then w:Destroy() end
    end
end

function OnPopulate(scenario)
    ScenarioUtils.InitializeArmies()
end

function OnStart(self)
    ForkThread(function()
        SetArmyUnitCap(1, 4000)
        local brain = ArmyBrains[1]
        brain:GiveStorage('MASS', 1000000)
        brain:GiveStorage('ENERGY', 1000000)
        brain:GiveResource('MASS', 1000000)
        brain:GiveResource('ENERGY', 1000000)
        local start = ScenarioUtils.GetMarker('ARMY_1').position
        local ax, az = FindSpot(start[1], start[3])
        if ax == nil then
            LOG('CROWD2 no land for the test')
            return
        end
        local army = brain.Name
        FactoryPhase(army, ax, az)
        WaitTicks(20)
        FormationPhase(army, ax, az)
        WaitTicks(20)
        DetourPhase(army, ax, az)
        LOG('CROWD2 DONE')
    end)
end
