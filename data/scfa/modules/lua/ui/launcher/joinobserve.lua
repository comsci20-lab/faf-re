-- Added in our engine implementation (issue #753): "Join as observer" in the launcher. FAF's lobby joins everyone as
-- a player, and seats a joiner as an observer only when no slot is free. So the launcher keeps the wish here, and the
-- room view (/scfa/modules/lua/ui/room/roomview.lua) turns the seat FAF's lobby gives into an observer's once.

--- How long a wish waits for the room, in seconds: a join that never reaches a room doesn't carry it into a later one.
--- As long as the launcher waits to resume a join after a restart (launcher.lua Resume), as game files may update first.
kWaitSeconds = 300

local wish = nil -- { uid = the game's id, at = seconds when asked }

local function Now()
    local clock = rawget(_G, 'GetSystemTimeSeconds')
    return clock and clock() or 0
end

--- The next join of game `uid` should end up observing.
function Request(uid)
    wish = { uid = uid, at = Now() }
end

--- A join as a player, a failed join or a wish the room has taken: nothing to do any more.
function Clear()
    wish = nil
end

--- Whether a wish waits; one older than kWaitSeconds is dropped.
function Pending()
    if wish and Now() - wish.at > kWaitSeconds then
        wish = nil
    end
    return wish ~= nil
end

--- The game id the wish is for, or nil.
function Uid()
    return Pending() and wish.uid or nil
end
