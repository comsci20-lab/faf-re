-- faf_re_crowd: sim half of the crowd pathing test (tools/scenarios/1p-crowd-assist.yaml).
-- Everything is ordered by this script, so a replay of the game holds no commands and plays the same
-- test under any pathing switch: record it once, then play it headless with the switch off and on.
--
-- Phase 1 (assist): a T3 engineer starts an experimental; 100 T1 engineers 60 units away are told to
-- assist it (IssueGuard, as the UI's assist does). Each second logs how many are working.
-- Phase 2 (one spot): 150 T1 tanks 60 units away are moved to one point, watched for 90 s. Each second logs how
-- many still move, how many are near the point, and how many are both (jammed: circling a goal they cannot take).
-- Lines: "CROWD <phase> t=<s> ..." every second, "CROWD <phase> RESULT ..." at the end, "CROWD DONE".

local ScenarioUtils = import('/lua/sim/ScenarioUtilities.lua')

local Builder = 'uel0309'
local Experimental = 'ueb2401'
local Engineer = 'uel0105'
local Tank = 'uel0201'
local Engineers = 100
local Tanks = 150
local Distance = 60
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

local function FindSpot(sx, sz, skip)
    for r = 60, 480, 8 do
        for i = 0, 31 do
            local a = i * math.pi / 16
            local x, z = sx + math.cos(a) * r, sz + math.sin(a) * r
            if IsOpenLand(x, z) and (skip == nil or VDist2(x, z, skip[1], skip[2]) > 2.5 * LandRadius) then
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

local function AssistPhase(army, cx, cz)
    local builder = CreateUnitHPR(Builder, army, cx, GetTerrainHeight(cx, cz), cz, 0, 0, 0)
    IssueBuildMobile({ builder }, { cx + 8, GetTerrainHeight(cx + 8, cz), cz }, Experimental, {})
    WaitTicks(30)
    local engineers = Grid(army, Engineer, Engineers, cx - Distance, cz, 2)
    IssueGuard(engineers, builder)
    LOG(string.format('CROWD assist START engineers=%d at (%.0f, %.0f) target (%.0f, %.0f)',
        Engineers, cx - Distance, cz, cx, cz))
    local half, most, all = -1, -1, -1
    for t = 1, 90 do
        WaitTicks(10)
        local working, moving = 0, 0
        for _, e in Alive(engineers) do
            if e:IsUnitState('Repairing') or e:IsUnitState('Building') then
                working = working + 1
            elseif e:IsUnitState('Moving') then
                moving = moving + 1
            end
        end
        if half < 0 and working * 2 >= Engineers then half = t end
        if most < 0 and working * 10 >= Engineers * 9 then most = t end
        if all < 0 and working >= Engineers then all = t end
        LOG(string.format('CROWD assist t=%d working=%d moving=%d other=%d', t, working, moving,
            Engineers - working - moving))
    end
    local working = 0
    for _, e in Alive(engineers) do
        if e:IsUnitState('Repairing') or e:IsUnitState('Building') then working = working + 1 end
    end
    LOG(string.format('CROWD assist RESULT half=%d most=%d all=%d final=%d', half, most, all, working))
    for _, e in Alive(engineers) do e:Destroy() end
    if not builder:IsDead() then builder:Destroy() end
end

local function SpotPhase(army, cx, cz)
    local tanks = Grid(army, Tank, Tanks, cx - Distance, cz, 2)
    IssueMove(tanks, { cx, GetTerrainHeight(cx, cz), cz })
    LOG(string.format('CROWD spot START tanks=%d target (%.0f, %.0f)', Tanks, cx, cz))
    -- jammed: near the point (within 15) and still moving, i.e. circling a goal it cannot take.
    local settled, moving60, jammed60 = -1, -1, -1
    local moving, near, jammed = 0, 0, 0
    for t = 1, 90 do
        WaitTicks(10)
        moving, near, jammed = 0, 0, 0
        for _, u in Alive(tanks) do
            local p = u:GetPosition()
            local isNear = VDist2(p[1], p[3], cx, cz) < 15
            local isMoving = u:IsUnitState('Moving')
            if isMoving then moving = moving + 1 end
            if isNear then near = near + 1 end
            if isNear and isMoving then jammed = jammed + 1 end
        end
        if settled < 0 and moving == 0 then settled = t end
        if t == 60 then moving60, jammed60 = moving, jammed end
        LOG(string.format('CROWD spot t=%d moving=%d near=%d jammed=%d', t, moving, near, jammed))
    end
    LOG(string.format('CROWD spot RESULT settled=%d stillmoving=%d jammed=%d at60 stillmoving=%d jammed=%d',
        settled, moving, jammed, moving60, jammed60))
    for _, u in Alive(tanks) do u:Destroy() end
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
            LOG('CROWD no land for the test')
            return
        end
        local army = brain.Name
        AssistPhase(army, ax, az)
        WaitTicks(20)
        SpotPhase(army, ax, az)
        LOG('CROWD DONE')
    end)
end
