-- Added in our engine implementation (Remastered UI look): where the interface's glass panels are, told to the engine
-- each frame (ScfaUi_Backdrop), which draws the world blurred behind them as the design does. A panel is a control and
-- a function giving its glass in design pixels from the control's top left: { x, y, w, h, cut }, the cut one number
-- or the four corners (top left, then clockwise).

local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
local LayoutHelpers = import('/lua/maui/layouthelpers.lua')

local kUnits = 0.8 -- the design's pixels are screen pixels at UI scale 1.25
local entries = setmetatable({}, { __mode = 'k' })
local driver = nil

local function Px()
    return kUnits * LayoutHelpers.GetPixelScaleFactor()
end

-- Whether a control shows: neither it nor a control above it hidden, and not faded out.
local function Shown(control)
    local at = control
    while at do
        if IsDestroyed(at) or at:IsHidden() then
            return false
        end
        at = at:GetParent()
    end
    if control.GetAlpha then
        local ok, alpha = pcall(control.GetAlpha, control)
        if ok and type(alpha) == 'number' and alpha < 0.05 then
            return false
        end
    end
    return true
end

local function Edges(control)
    return control.Left(), control.Top(), control.Width(), control.Height()
end

-- A panel's glass rectangles in screen pixels, from its edges and the scale.
local function Rects(shapes, left, top, width, height, px)
    local rects = {}
    local ok, glass = pcall(shapes, width / px, height / px)
    if ok and glass then
        for _, g in glass do
            local c = g[5] or 0
            local a, b, d, e = c, c, c, c
            if type(c) == 'table' then
                a, b, d, e = c[1], c[2], c[3], c[4]
            end
            table.insert(rects, { left + g[1] * px, top + g[2] * px, left + (g[1] + g[3]) * px,
                top + (g[2] + g[4]) * px, a * px, b * px, d * px, e * px })
        end
    end
    return rects
end

-- Each panel's rectangles, made again only when it moves, changes size or the scale changes; and the one list handed
-- to the engine, filled again each frame without new tables.
local made = setmetatable({}, { __mode = 'k' })
local list, listCount = {}, 0

local function Collect()
    local n = 0
    if Remaster.Enabled() then
        local px = Px()
        for control, shapes in pairs(entries) do
            if Shown(control) then
                local ok, left, top, width, height = pcall(Edges, control)
                if ok then
                    local m = made[control]
                    if not m or m.left ~= left or m.top ~= top or m.width ~= width or m.height ~= height or
                        m.px ~= px or m.shapes ~= shapes then
                        m = { left = left, top = top, width = width, height = height, px = px, shapes = shapes,
                            rects = Rects(shapes, left, top, width, height, px) }
                        made[control] = m
                    end
                    for _, r in m.rects do
                        n = n + 1
                        list[n] = r
                    end
                end
            end
        end
    end
    for i = n + 1, listCount do
        list[i] = nil
    end
    listCount = n
    return list
end

local function Drive()
    if driver and not IsDestroyed(driver) then
        return
    end
    local Group = import('/lua/maui/group.lua').Group
    driver = Group(GetFrame(0))
    driver:DisableHitTest()
    driver.Left:Set(0)
    driver.Top:Set(0)
    driver.Width:Set(1)
    driver.Height:Set(1)
    driver:SetNeedsFrameUpdate(true)
    driver.OnFrame = function(self, delta)
        local ok, list = pcall(Collect)
        ScfaUi_Backdrop(ok and list or {})
    end
end

--- Blurs the world behind `control`'s glass: `shapes(w, h)` gives it for the control's size in design pixels.
function Add(control, shapes)
    if not rawget(_G, 'ScfaUi_Backdrop') or not control then
        return
    end
    entries[control] = shapes
    Drive()
end

--- Glass over `control` and its padding (a frame's picture): frame `name`'s glass (vector.lua GlassOf).
function AddFrame(control, name, padLeft, padTop, padRight, padBottom)
    local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')
    Add(control, function(w, h)
        local glass = Vector.GlassOf(name, w - padLeft - padRight, h - padTop - padBottom)
        if not glass then
            return nil
        end
        local out = {}
        for _, g in glass do
            table.insert(out, { g[1] + padLeft, g[2] + padTop, g[3], g[4], g[5] })
        end
        return out
    end)
end

function Remove(control)
    entries[control] = nil
end

--- The rectangles told to the engine last, for tests: one line per panel.
function Describe()
    local out = {}
    for _, a in Collect() do
        table.insert(out, string.format('%d,%d %dx%d', a[1], a[2], a[3] - a[1], a[4] - a[2]))
    end
    return out
end
