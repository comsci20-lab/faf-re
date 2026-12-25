-- The chat's window at the design's place (the ChatInterface.lua hook), until the player gives it one: asked anew each
-- frame, as the place depends on the UI scale, the unit view and the minimap.

--- One frame's look at `win`: puts it at the place `win._scfaWanted` says (its top, bottom, left and right), if it has
--- one, and says whether its size changed, so that it is drawn for the new one. While FAF's Window moves or sizes the
--- window by a drag (_sizeLock), it is left to the drag, whose end drops _scfaWanted.
function Follow(win)
    if not win._scfaWanted or win._sizeLock then
        return false
    end
    local top, bottom, left, right = win._scfaWanted()
    if top == win.Top() and bottom == win.Bottom() and left == win.Left() and right == win.Right() then
        return false
    end
    local resized = bottom - top ~= win.Bottom() - win.Top() or right - left ~= win.Right() - win.Left()
    win.Top:Set(top)
    win.Bottom:Set(bottom)
    win.Left:Set(left)
    win.Right:Set(right)
    return resized
end
