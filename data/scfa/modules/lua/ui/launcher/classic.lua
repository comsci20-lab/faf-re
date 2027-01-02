-- The Classic look's frames and buttons: the game's own pictures (the lobby's frame, the medium button) in the colours
-- of the faction whose interface the player has, cut into pieces so that they fit a card or a button of any size.

local UIUtil = import('/lua/ui/uiutil.lua')
local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local Bitmap = import('/lua/maui/bitmap.lua').Bitmap

local function Scale(units)
    return LayoutHelpers.ScaleNumber(units)
end

-- A part of a picture: `cut` says where it is in it, as { left, top, right, bottom } shares of its size.
local function Piece(parent, path, cut)
    local piece = Bitmap(parent, UIUtil.UIFile(path))
    piece:SetUV(cut[1], cut[2], cut[3], cut[4])
    piece:DisableHitTest()
    piece.Depth:Set(function() return parent.Depth() end)
    return piece
end

local function Place(piece, left, top, right, bottom)
    piece.Left:Set(left)
    piece.Top:Set(top)
    piece.Right:Set(right)
    piece.Bottom:Set(bottom)
    piece.Width:Set(function() return piece.Right() - piece.Left() end)
    piece.Height:Set(function() return piece.Bottom() - piece.Top() end)
end

-- The frame's corners are 80 units of which the outer 58 are its own, and its line runs 13 units inside its edge.
local kFrame = '/scx_menu/lan-game-lobby/frame/'
local kCorner, kOutside, kFramePicture = 58, 13, 80

--- The game's lobby frame around `panel`, its pieces in a list. On a small panel its corners shrink.
function Frame(panel)
    local near, far = kCorner / kFramePicture, 1 - kCorner / kFramePicture
    local function left() return panel.Left() - Scale(kOutside) end
    local function top() return panel.Top() - Scale(kOutside) end
    local function right() return panel.Right() + Scale(kOutside) end
    local function bottom() return panel.Bottom() + Scale(kOutside) end
    local function Corner()
        local least = math.min(panel.Right() - panel.Left(), panel.Bottom() - panel.Top()) + 2 * Scale(kOutside)
        return math.max(0, math.min(Scale(kCorner), math.floor(least / 2)))
    end
    local function left2() return left() + Corner() end
    local function top2() return top() + Corner() end
    local function right2() return right() - Corner() end
    local function bottom2() return bottom() - Corner() end
    local pieces = {}
    local function Add(name, cut, a, b, c, d)
        local piece = Piece(panel, kFrame .. name .. '.dds', cut)
        Place(piece, a, b, c, d)
        table.insert(pieces, piece)
    end
    Add('topLeft', { 0, 0, near, near }, left, top, left2, top2)
    Add('topRight', { far, 0, 1, near }, right2, top, right, top2)
    Add('bottomLeft', { 0, far, near, 1 }, left, bottom2, left2, bottom)
    Add('bottomRight', { far, far, 1, 1 }, right2, bottom2, right, bottom)
    Add('top', { 0.4, 0, 0.5, near }, left2, top, right2, top2)
    Add('bottom', { 0.4, far, 0.5, 1 }, left2, bottom2, right2, bottom)
    Add('left', { 0, 0.4, near, 0.5 }, left, top2, left2, bottom2)
    Add('right', { far, 0.4, 1, 0.5 }, right2, top2, right, bottom2)
    return pieces
end

-- The button's picture has a free margin; its ends are 24 x 12 units.
local kButtonWide, kButtonHigh, kArea, kEndWide, kEndHigh = 132, 44, { 16, 3, 116, 40 }, 24, 12

--- The game's metal button over the whole of `control`, in `state` ('up', 'over', 'dis').
function Plate(control, state)
    local path = '/BUTTON/medium/_btn_' .. state .. '.dds'
    local across = { kArea[1] / kButtonWide, (kArea[1] + kEndWide) / kButtonWide, (kArea[3] - kEndWide) / kButtonWide,
        kArea[3] / kButtonWide }
    local down = { kArea[2] / kButtonHigh, (kArea[2] + kEndHigh) / kButtonHigh, (kArea[4] - kEndHigh) / kButtonHigh,
        kArea[4] / kButtonHigh }
    local function EndHigh() return math.min(Scale(kEndHigh), math.floor((control.Bottom() - control.Top()) / 2)) end
    local function EndWide() return math.min(Scale(kEndWide), math.floor((control.Right() - control.Left()) / 2)) end
    local x = { control.Left, function() return control.Left() + EndWide() end,
        function() return control.Right() - EndWide() end, control.Right }
    local y = { control.Top, function() return control.Top() + EndHigh() end,
        function() return control.Bottom() - EndHigh() end, control.Bottom }
    for column = 1, 3 do
        for row = 1, 3 do
            Place(Piece(control, path, { across[column], down[row], across[column + 1], down[row + 1] }),
                x[column], y[row], x[column + 1], y[row + 1])
        end
    end
end

--- The picture of the faction behind the game's lobby, or nil where the files have none.
function Backdrop()
    local skin = UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName() or 'uef'
    for _, name in { skin, 'uef' } do
        local path = '/textures/ui/common/BACKGROUND/faction/faction-background-paint_' .. name .. '_bmp.dds'
        if DiskGetFileInfo(path) then
            return path
        end
    end
    return nil
end
