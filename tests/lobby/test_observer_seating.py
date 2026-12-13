"""Exercise the classic lobby overlay with mocked FAF roster events and UI frames."""

import unittest
from pathlib import Path

from lupa.lua51 import LuaRuntime


HOOK = Path(__file__).resolve().parents[2] / "data/scfa/lua/ui/lobby/lobby.lua"
LOBBY = """
local commands = {}
local function roster()
    return setmetatable({}, {__index = {pairs = pairs}})
end
gameInfo = {
    Observers = roster(), PlayerOptions = roster(), ClosedSlots = {},
    firstUpdateAvailableSlotsDone = true,
}
GUI = {uiCreated = true}
numOpenSlots = 4
localPlayerID, hostID = 10, 20
gameInfo.Observers[3] = {OwnerID = localPlayerID}
lobbyComm = {IsHost = function() return localPlayerID == hostID end}

function FindObserverSlotForID(id)
    for slot, observer in gameInfo.Observers:pairs() do
        if observer.OwnerID == id then return slot end
    end
end
function FindSlotForID(id)
    for slot, player in gameInfo.PlayerOptions:pairs() do
        if player.Human and player.OwnerID == id then return slot end
    end
end
function IsObserver(id) return FindObserverSlotForID(id) ~= nil end
function IsPlayer(id) return FindSlotForID(id) ~= nil end

local function refreshObserverList() end
local function UpdateGame() refreshObserverList() end
function ClearSlotInfo() refreshObserverList() end
function SetSlotInfo() refreshObserverList() end
function observerAdded() refreshObserverList() end
function redraw() UpdateGame() end

local waiting = {}
function WaitFrames() coroutine.yield() end
function ForkThread(callback, ...)
    local thread = coroutine.create(callback)
    assert(coroutine.resume(thread, ...))
    if coroutine.status(thread) ~= 'dead' then table.insert(waiting, thread) end
    return thread
end
function nextFrame()
    local current = waiting
    waiting = {}
    for _, thread in ipairs(current) do
        assert(coroutine.resume(thread))
        if coroutine.status(thread) ~= 'dead' then table.insert(waiting, thread) end
    end
end

requests = {}
local function DoSlotBehavior(slot, action)
    assert(action == 'occupy' and IsObserver(localPlayerID))
    assert(slot >= 1 and slot <= numOpenSlots)
    assert(not gameInfo.PlayerOptions[slot] and not gameInfo.ClosedSlots[slot])
    table.insert(requests, slot)
    if lobbyComm:IsHost() then
        gameInfo.Observers[FindObserverSlotForID(localPlayerID)] = nil
        gameInfo.PlayerOptions[slot] = {Human = true, OwnerID = localPlayerID, Ready = true}
        SetSlotInfo(slot, gameInfo.PlayerOptions[slot])
    end
end

-- The rest of the append-only overlay installs its unrelated hooks when loaded.
local function TryLaunch() end
function CreateLobby() end
function HasCommandLineArg() return false end
function import(path)
    if path == '/scfa/modules/lua/ui/room/roomview.lua' then
        return {Current = function() return view end}
    elseif path == '/scfa/modules/lua/ui/lobby/restore.lua' then
        return {Available = function() return false end}
    end
    return {}
end
Prefs = {GetFromCurrentProfile = function() end}
function LOG() end
function WARN(message) error(message) end
"""


class ObserverSeatingTests(unittest.TestCase):
    def setUp(self):
        self.lua = LuaRuntime()
        self.lua.execute(LOBBY + HOOK.read_text())

    def test_room_uses_rating_order_without_moving_players(self):
        self.lua.execute("""
            numOpenSlots = 6
            local players = gameInfo.PlayerOptions
            players[2] = {Human = false, PL = 2000}
            players[3] = {Human = true, PL = '900'}
            players[4] = {Human = true, PL = 1200}
            players[5] = {Human = true}
            players[6] = {Human = true, PL = 1200}
            local function order()
                local slots = {}
                for _, entry in ipairs(ScfaLobbyApi.RatedSlotOrder()) do
                    table.insert(slots, entry.slot)
                end
                return table.concat(slots, ',')
            end
            assert(order() == '4,6,3,5,2,1')
            players[3].PL = 1500
            players[6] = nil
            assert(order() == '3,4,5,2,1,6')
            assert(not players[1] and not players[2].Human and players[3].PL == 1500)
        """)

    def test_first_playable_slot_on_observer_added(self):
        self.lua.execute("""
            gameInfo.PlayerOptions[1] = {Human = true, OwnerID = hostID}
            gameInfo.ClosedSlots[2] = true
            observerAdded()
            nextFrame()
            assert(#requests == 1 and requests[1] == 3)
            assert(IsObserver(localPlayerID) and not gameInfo.PlayerOptions[3])
            SetSlotInfo(1); redraw(); nextFrame()
            assert(#requests == 1)
            gameInfo.PlayerOptions[3] = {Human = true, OwnerID = 30}
            SetSlotInfo(3); nextFrame()
            assert(#requests == 2 and requests[2] == 4)
        """)

    def test_full_lobby_retries_when_a_slot_opens(self):
        self.lua.execute("""
            numOpenSlots = 2
            gameInfo.PlayerOptions[1] = {Human = false, OwnerID = hostID}
            gameInfo.ClosedSlots[2] = true
            redraw(); nextFrame()
            assert(#requests == 0)
            gameInfo.ClosedSlots[2] = false
            ClearSlotInfo(2); nextFrame()
            assert(#requests == 1 and requests[1] == 2)
            gameInfo.PlayerOptions[2] = {Human = true, OwnerID = 30}
            SetSlotInfo(2); nextFrame()
            gameInfo.PlayerOptions[2] = nil
            ClearSlotInfo(2); nextFrame()
            assert(#requests == 2 and requests[2] == 2)
        """)

    def test_waits_for_settled_roster(self):
        self.lua.execute("""
            ClearSlotInfo(1)
            gameInfo.PlayerOptions[1] = {Human = true, OwnerID = hostID}
            SetSlotInfo(1); nextFrame()
            assert(#requests == 1 and requests[1] == 2)
        """)

    def test_pending_slot_taken_and_released_in_one_frame(self):
        self.lua.execute("""
            numOpenSlots = 1
            observerAdded(); nextFrame()
            assert(#requests == 1 and requests[1] == 1)
            gameInfo.PlayerOptions[1] = {Human = true, OwnerID = hostID}
            SetSlotInfo(1)
            gameInfo.PlayerOptions[1] = nil
            ClearSlotInfo(1); nextFrame()
            assert(#requests == 2 and requests[2] == 1)
        """)

    def test_queued_move_does_not_cross_lobbies(self):
        self.lua.execute("""
            redraw()
            GUI = {uiCreated = true}
            lobbyComm = {IsHost = function() return false end}
            nextFrame()
            assert(#requests == 0)
            observerAdded(); nextFrame()
            assert(#requests == 1)
        """)

    def test_host_conversion_can_redraw_synchronously(self):
        self.lua.execute("""
            hostID = localPlayerID
            redraw(); nextFrame(); nextFrame()
            assert(#requests == 1 and FindSlotForID(localPlayerID) == 1)
        """)

    def test_eligibility_is_checked_before_sending(self):
        for change in (
            "singlePlayer = true",
            "view = {classic = false}",
            "ServerLobbyControl = 'organiser'",
            "GUI.uiCreated = false",
            "gameInfo.firstUpdateAvailableSlotsDone = false",
            "gameInfo.Observers[3] = {OwnerID = 30}",
            "gameInfo.PlayerOptions[1] = {Human = true, OwnerID = localPlayerID}",
            "gameInfo.PlayerOptions = {}",
            "lobbyComm = nil",
            "lobbyComm = {IsHost = function() return false end}",
        ):
            with self.subTest(change=change):
                lua = LuaRuntime()
                lua.execute(LOBBY + HOOK.read_text())
                lua.execute("redraw(); " + change + "; nextFrame(); assert(#requests == 0)")


if __name__ == "__main__":
    unittest.main()
