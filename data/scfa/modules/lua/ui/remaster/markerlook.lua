-- A named marker on the map in the updated look (social.js pings()): the pin and the name's plate drawn as vectors, the
-- name in the design's white. The game's marker (WorldView.DisplayPing) keeps its controls, places and clicks; its
-- plate is five pictures, which are made clear, and one frame (vector.lua's `marker`) lies where they are. With Updated
-- map pings or the look off a marker gets the game's own back.

local Group = import('/lua/maui/group.lua').Group
local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local UIUtil = import('/lua/ui/uiutil.lua')

local kPieces = { 'BGLeft', 'StretchLeft', 'BGMid', 'StretchRight', 'BGRight' }

-- The game's plate leaves 3 units clear at each end and 8 above; its lines are 24 apart.
local function Plate(marker)
    local plate = Group(marker, 'marker plate')
    plate:DisableHitTest()
    plate.Left:Set(function() return marker.BGLeft.Left() + LayoutHelpers.ScaleNumber(3) end)
    plate.Right:Set(function() return marker.BGRight.Right() - LayoutHelpers.ScaleNumber(3) end)
    plate.Top:Set(function() return marker.BGMid.Top() + LayoutHelpers.ScaleNumber(8) end)
    plate.Height:Set(function() return LayoutHelpers.ScaleNumber(24) end)
    plate.Depth:Set(function() return marker.BGMid.Depth() end)
    local frame = import('/scfa/modules/lua/ui/remaster/frame.lua').Attach(plate, 'marker', UIUtil.GetCurrentSkinName())
    if not frame then
        plate:Destroy()
        return nil
    end
    -- made after the game hid the marker, whose controls it shows again itself
    if marker:IsHidden() then
        plate:Hide()
    end
    return plate
end

--- Gives `marker` (a WorldView.Markers entry) the look that is on now.
function Apply(marker)
    local updated = import('/scfa/modules/lua/ui/remaster/remaster.lua').MapPings()
    local plate = rawget(marker, '_scfaPlate')
    if plate then
        plate:Destroy()
        rawset(marker, '_scfaPlate', nil)
    end
    plate = updated and Plate(marker) or nil
    rawset(marker, '_scfaPlate', plate)
    for _, name in kPieces do
        if marker[name] then
            marker[name]:SetAlpha(plate and 0 or 1)
        end
    end
    -- set again, so the texture swap gives the pin of the look that is on
    marker.Marker:SetTexture(UIUtil.UIFile('/game/ping_marker/ping_marker-01.dds'))
    if updated then
        marker.Name:SetFont(UIUtil.titleFont, 14 * 0.8 * 1.25)
        marker.Name:SetColor('fff1f6f7')
    else
        marker.Name:SetFont(UIUtil.bodyFont, 14)
        marker.Name:SetColor('ff00cc00')
    end
    marker.Name:SetDropShadow(not updated)
end

--- Gives every marker on the map the look that is on now.
function ApplyAll()
    for _, view in import('/lua/ui/game/worldview.lua').GetWorldViews() do
        for _, owned in view.Markers or {} do
            for _, marker in owned do
                Apply(marker)
            end
        end
    end
end
