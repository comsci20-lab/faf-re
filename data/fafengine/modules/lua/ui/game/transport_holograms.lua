-- data/fafengine/modules/lua/ui/game/transport_holograms.lua
-- Clean, lightweight 3D hologram preview for cargo units at transport unload waypoints.
-- Directly delegates selection to C++ SelectCargoUnits, preserving native CommandMode and Sim determinism.
-- Order lines and waypoint markers are rendered natively by the C++ engine UICommandGraph.

local WorldMesh = nil
local function GetWorldMeshClass()
    if not WorldMesh then
        local ok, mod = pcall(import, '/lua/ui/controls/worldmesh.lua')
        if ok and type(mod) == 'table' and rawget(mod, 'WorldMesh') then
            WorldMesh = mod.WorldMesh
        end
    end
    return WorldMesh
end

local function SafeGet(tbl, key)
    if type(tbl) ~= 'table' then return nil end
    local ok, val = pcall(function() return tbl[key] end)
    return ok and val or nil
end

local function GetSurfaceY(x, z, defaultY)
    local getSurf = rawget(_G, 'GetSurfaceHeight') or rawget(_G, 'GetTerrainHeight')
    if getSurf and x and z then
        local ok, h = pcall(getSurf, x, z)
        if ok and type(h) == 'number' then return h end
    end
    return defaultY or 0
end

local function GetCargoUnits(transport)
    if not transport then return {} end
    local getAttached = rawget(_G, 'GetAttachedUnitsList')
    if getAttached then
        local ok, list = pcall(getAttached, { transport })
        if ok and type(list) == 'table' then
            return list
        end
    end
    local getCargo = SafeGet(transport, 'GetCargo')
    if getCargo then
        local ok, list = pcall(getCargo, transport)
        if ok and type(list) == 'table' then
            return list
        end
    end
    return {}
end

local function IsUnloadCommand(cmdType)
    return cmdType == 'Unload' or cmdType == 'TransportUnloadUnits' or cmdType == 'TransportUnloadSpecificUnits'
        or cmdType == 'DetachFromTransport' or cmdType == 'UnitCommandUnload'
end

local function CommandPosition(cmd)
    local pos = cmd.position or cmd.target
    if not pos then return nil end
    local px = pos[1] or pos.x
    local py = pos[2] or pos.y or 0
    local pz = pos[3] or pos.z
    if px and pz then
        return { px, py, pz }
    end
    return nil
end

--- Whether the unload `cmd` of picked cargo drops `unit`: the order names it (the sim's copy of its units),
--- or, before that copy first arrives, the order is in the unit's own queue.
local function SpecificUnloadDrops(cmd, unit, uid)
    if type(cmd.unloadUnits) == 'table' then
        for _, id in ipairs(cmd.unloadUnits) do
            if id == uid then return true end
        end
    end
    if cmd.ID and unit.GetCommandQueue then
        local ok, queue = pcall(unit.GetCommandQueue, unit)
        if ok and type(queue) == 'table' then
            for _, own in ipairs(queue) do
                if own.ID == cmd.ID then return true end
            end
        end
    end
    return false
end

--- Where each carried unit leaves the transport: { [entityId] = drop point }, the points in queue order as
--- { position, count }. An unload of picked cargo drops the units it names; a plain unload drops all the rest,
--- so orders after it drop nothing. A unit no queued unload drops gets no entry.
local function FindCargoDropPoints(transport, cargo)
    local dropOf, points = {}, {}
    if not transport or not transport.GetCommandQueue then return dropOf, points end
    local queue = transport:GetCommandQueue()
    if not queue then return dropOf, points end

    local ids = {}
    for i, unit in ipairs(cargo) do
        ids[i] = unit.GetEntityId and unit:GetEntityId()
    end

    local left = 0
    for i = 1, table.getn(cargo) do
        if ids[i] then left = left + 1 end
    end

    for _, cmd in ipairs(queue) do
        if left == 0 then break end
        local cmdType = cmd.type or cmd.commandType
        local pos = IsUnloadCommand(cmdType) and CommandPosition(cmd)
        if pos then
            local point = { position = pos, count = 0 }
            for i, unit in ipairs(cargo) do
                local uid = ids[i]
                if uid and not dropOf[uid]
                    and (cmdType ~= 'TransportUnloadSpecificUnits' or SpecificUnloadDrops(cmd, unit, uid)) then
                    dropOf[uid] = point
                    point.count = point.count + 1
                    left = left - 1
                end
            end
            if point.count > 0 then
                table.insert(points, point)
            end
        end
    end
    return dropOf, points
end

TransportHolograms = {
    _trackedTransports = {}, -- [entityId] = transport UserUnit
    _activeHolograms = {},   -- [hologramId] = { mesh, unit, transport, position = {x,y,z}, radius }
    _nextHologramId = 1,
}

function TransportHolograms:IsEnabled()
    -- A replay viewer issues no orders, so there are no pre-orders and no holograms to pick.
    local isReplay = rawget(_G, 'SessionIsReplay')
    if isReplay and isReplay() then
        return false
    end
    local fn = rawget(_G, 'IsTransportPreOrdersEnabled')
    if fn then
        local ok, val = pcall(fn)
        if ok and val ~= nil then
            return (val == true or val == 1)
        end
    end

    -- Fallback: check profile preferences options table
    local getPref = rawget(_G, 'GetPreference')
    if getPref then
        local ok, opts = pcall(getPref, 'options')
        if ok and type(opts) == 'table' and opts.transport_preorders ~= nil then
            return opts.transport_preorders == 1
        end
        local ok2, direct = pcall(getPref, 'transport_preorders')
        if ok2 and direct ~= nil then
            return direct == 1
        end
    end

    local Prefs = nil
    pcall(function() Prefs = import('/lua/user/prefs.lua') end)
    if Prefs and Prefs.GetFromCurrentProfile then
        local ok, opts = pcall(Prefs.GetFromCurrentProfile, 'options')
        if ok and type(opts) == 'table' and opts.transport_preorders ~= nil then
            return opts.transport_preorders == 1
        end
    end

    return false
end

function TransportHolograms:RegisterTransport(transport)
    if not self:IsEnabled() then return end
    if not transport or not transport.GetEntityId then return end
    local id = transport:GetEntityId()
    if id and not self._trackedTransports[id] then
        self._trackedTransports[id] = transport
    end
end

function TransportHolograms:UnregisterTransport(transportId)
    self._trackedTransports[transportId] = nil
    self:ClearHologramsForTransport(transportId)
end

function TransportHolograms:ClearHologramsForTransport(transportId)
    for hid, holo in pairs(self._activeHolograms) do
        if holo.transportId == transportId then
            if holo.unit and holo.unit.ClearSelectionBracketPositionOverride then
                pcall(holo.unit.ClearSelectionBracketPositionOverride, holo.unit)
            end
            if holo.mesh and holo.mesh.Destroy then
                pcall(holo.mesh.Destroy, holo.mesh)
            end
            self._activeHolograms[hid] = nil
        end
    end
end

function TransportHolograms:ClearAll()
    for _, holo in pairs(self._activeHolograms) do
        if holo.unit and holo.unit.ClearSelectionBracketPositionOverride then
            pcall(holo.unit.ClearSelectionBracketPositionOverride, holo.unit)
        end
        if holo.mesh and holo.mesh.Destroy then
            pcall(holo.mesh.Destroy, holo.mesh)
        end
    end
    self._activeHolograms = {}
    self._trackedTransports = {}
end

function TransportHolograms:CreateHologramMesh(unit, worldPos)
    local WM = GetWorldMeshClass()
    if not WM then return nil end

    local bpId = nil
    if unit.GetUnitId then
        local ok, id = pcall(unit.GetUnitId, unit)
        if ok and id then bpId = id end
    end
    if not bpId and unit.GetBlueprint then
        local ok, bp = pcall(unit.GetBlueprint, unit)
        if ok and bp then
            bpId = bp.BlueprintId or bp.id or bp.Source
        end
    end
    if not bpId then return nil end

    local mesh = WM()
    if not mesh then return nil end

    local ok, err = pcall(function()
        mesh:SetMesh({
            BlueprintID = bpId,
            ShaderName = 'UnitPlace',
            Color = '6633ccff',
        })
    end)
    if not ok then
        pcall(mesh.Destroy, mesh)
        return nil
    end

    -- Translucent holographic cyan tint (ARGB: 0x7733ccff)
    if mesh.SetColor then
        pcall(mesh.SetColor, mesh, '6633ccff')
    end
    if mesh.SetStance then
        pcall(mesh.SetStance, mesh, worldPos)
    end
    if mesh.SetHidden then
        pcall(mesh.SetHidden, mesh, false)
    end

    return mesh
end

function TransportHolograms:Update()
    if not self:IsEnabled() then
        if next(self._activeHolograms) ~= nil then
            for hid, holo in pairs(self._activeHolograms) do
                if holo.unit and holo.unit.ClearSelectionBracketPositionOverride then
                    pcall(holo.unit.ClearSelectionBracketPositionOverride, holo.unit)
                end
                if holo.mesh and holo.mesh.Destroy then
                    pcall(holo.mesh.Destroy, holo.mesh)
                end
            end
            self._activeHolograms = {}
        end
        return
    end

    local focusArmy = -1
    local getFocusArmy = rawget(_G, 'GetFocusArmy')
    if getFocusArmy then
        focusArmy = getFocusArmy()
    end

    -- 1. Validate tracked transports
    for tid, transport in pairs(self._trackedTransports) do
        local isDead = (transport.IsDead and transport:IsDead())
            or (transport.DestroyQueued and transport:DestroyQueued())
        local army = (transport.GetArmy and transport:GetArmy()) or -1

        if isDead or (focusArmy >= 0 and army ~= focusArmy) then
            self:UnregisterTransport(tid)
        else
            local cargo = GetCargoUnits(transport)
            local dropOf, points = FindCargoDropPoints(transport, cargo)
            if table.getn(points) == 0 then
                self:ClearHologramsForTransport(tid)
            else
                self:SyncHologramsForTransport(tid, transport, cargo, dropOf)
            end
        end
    end

    -- 2. Highlight holograms whose real units are selected
    local getSelected = rawget(_G, 'GetSelectedUnits')
    local selectedUnits = getSelected and getSelected() or {}
    local selectedSet = {}
    if type(selectedUnits) == 'table' then
        for _, u in ipairs(selectedUnits) do
            local uid = u.GetEntityId and u:GetEntityId()
            if uid then selectedSet[uid] = true end
        end
    end

    for _, holo in pairs(self._activeHolograms) do
        local uid = holo.unit and holo.unit.GetEntityId and holo.unit:GetEntityId()
        local isSel = uid and selectedSet[uid] or false

        if holo.mesh and holo.mesh.SetColor then
            if isSel then
                pcall(holo.mesh.SetColor, holo.mesh, '88ffff66') -- Bright golden cyan for selected
            else
                pcall(holo.mesh.SetColor, holo.mesh, '6633ccff') -- Normal cyan hologram
            end
        end
    end
end

--- `dropOf` from FindCargoDropPoints: each drop point gets a ring of the units it drops; a unit no unload
--- drops has no hologram.
function TransportHolograms:SyncHologramsForTransport(tid, transport, cargo, dropOf)
    local placedAt = {} -- [drop point] = units placed on its ring so far

    -- Existing holograms for this transport
    local existing = {}
    for hid, holo in pairs(self._activeHolograms) do
        if holo.transportId == tid then
            local uid = holo.unit and holo.unit.GetEntityId and holo.unit:GetEntityId()
            if uid then existing[uid] = hid end
        end
    end

    local currentCargoIds = {}
    for _, unit in ipairs(cargo) do
        local uid = unit.GetEntityId and unit:GetEntityId()
        local point = uid and dropOf[uid]
        if point then
            currentCargoIds[uid] = true

            -- Calculate world position: the unit's place on its drop point's ring
            local unloadPos = point.position
            local count = point.count
            local slot = placedAt[point] or 0
            placedAt[point] = slot + 1
            local radius = (count > 1) and (1.8 + 0.4 * math.sqrt(count)) or 0.0
            local angle = (count > 1) and (2.0 * math.pi * slot / count) or 0.0
            local gx = unloadPos[1] + radius * math.cos(angle)
            local gz = unloadPos[3] + radius * math.sin(angle)
            local gy = GetSurfaceY(gx, gz, unloadPos[2]) + 0.1
            local worldPos = { gx, gy, gz }

            -- Set selection bracket override so C++ SelectionBracketRenderer draws the selection square at worldPos
            if unit.SetSelectionBracketPositionOverride then
                pcall(unit.SetSelectionBracketPositionOverride, unit, worldPos)
            end

            local hid = existing[uid]
            if hid and self._activeHolograms[hid] then
                -- Update position
                local holo = self._activeHolograms[hid]
                holo.position = worldPos
                if holo.mesh and holo.mesh.SetStance then
                    pcall(holo.mesh.SetStance, holo.mesh, worldPos)
                end
            else
                -- Spawn new hologram
                local mesh = self:CreateHologramMesh(unit, worldPos)
                if mesh then
                    self._nextHologramId = self._nextHologramId + 1
                    local newHid = self._nextHologramId
                    self._activeHolograms[newHid] = {
                        mesh = mesh,
                        unit = unit,
                        transport = transport,
                        transportId = tid,
                        position = worldPos,
                        radius = 2.0,
                    }
                end
            end
        end
    end

    -- Remove any disembarked / destroyed cargo holograms
    for uid, hid in pairs(existing) do
        if not currentCargoIds[uid] then
            local holo = self._activeHolograms[hid]
            if holo then
                if holo.unit and holo.unit.ClearSelectionBracketPositionOverride then
                    pcall(holo.unit.ClearSelectionBracketPositionOverride, holo.unit)
                end
                if holo.mesh and holo.mesh.Destroy then
                    pcall(holo.mesh.Destroy, holo.mesh)
                end
            end
            self._activeHolograms[hid] = nil
        end
    end
end

function TransportHolograms:HandleWorldClick(view, event)
    if not self:IsEnabled() then return false end
    if not view or not view.Project or not event then return false end
    if event.Type ~= 'ButtonPress' or not (event.Modifiers and event.Modifiers.Left) then
        return false
    end

    local okCmd, cmdMode = pcall(import, '/lua/ui/game/commandmode.lua')
    if okCmd and cmdMode and cmdMode.InCommandMode and cmdMode.InCommandMode() then
        return false
    end

    local mx = event.MouseX
    local my = event.MouseY
    if not mx or not my then return false end

    local vLeft = view.Left and view.Left() or 0
    local vTop = view.Top and view.Top() or 0
    mx = mx - vLeft
    my = my - vTop

    local bestHolo = nil
    local bestDistSq = 1600 -- 40 pixels radius squared

    -- Project mirrors a point behind the camera onto the screen; IsInView skips it.
    local isInView = view.IsInView
    for _, holo in pairs(self._activeHolograms) do
        if holo.position and (not isInView or isInView(view, holo.position)) then
            local ok, screenPos = pcall(view.Project, view, holo.position)
            if ok and screenPos and screenPos[1] and screenPos[2] then
                local sx = screenPos[1]
                local sy = screenPos[2]
                if sx >= 0 and sy >= 0 then
                    local dx = sx - mx
                    local dy = sy - my
                    local d2 = dx * dx + dy * dy
                    if d2 < bestDistSq then
                        bestDistSq = d2
                        bestHolo = holo
                    end
                end
            end
        end
    end

    if bestHolo and bestHolo.unit then
        local isShift = (event.Modifiers and event.Modifiers.Shift == true) or false
        local selectCargo = rawget(_G, 'SelectCargoUnits')
        if selectCargo then
            selectCargo({ bestHolo.unit }, isShift)
            return true
        end
    end

    return false
end

-- Export module functions directly to module table
function Update()
    TransportHolograms:Update()
end

function HandleWorldClick(view, event)
    return TransportHolograms:HandleWorldClick(view, event)
end

function RegisterTransport(transport)
    TransportHolograms:RegisterTransport(transport)
end

function ClearAll()
    TransportHolograms:ClearAll()
end

function IsEnabled()
    return TransportHolograms:IsEnabled()
end
