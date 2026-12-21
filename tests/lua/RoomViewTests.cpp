// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"
#include "moho/lua/CScrLuaInitForm.h"

namespace
{
  class RoomView : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/../room/roomview.lua", std::ios::binary);
      ASSERT_TRUE(in.good());
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      Run(
        R"(
        local prop = setmetatable({Set = function() end}, {__call = function() return 100 end})
        local function control()
            return setmetatable({DisableHitTest = function() end}, {__index = function(_, key)
                if key ~= 'over' and key ~= 'overPart' and key ~= 'displayPosition' then return prop end
            end})
        end
        local widgets = setmetatable({
            Colors = {}, Scale = function(n) return n * 2 end,
            HitArea = function(c, handler) c.hit = handler; return control() end,
            Dropdown = function(anchor, items, pick) menu = {items = items, pick = pick} end,
        }, {__index = function() return control end})
        function import() return widgets end
      )" +
        source + R"(
        now = 100
        function GetSystemTimeSeconds() return now end
        players = {[2] = {Human = true, OwnerID = 42, PlayerName = 'Guest'}}
        peer = {id = '42', login = 'Guest', connected = true}
        view = setmetatable({
            api = {
                GameInfo = function() return {PlayerOptions = players} end,
                LocalPlayerID = function() return 1 end,
                IsSinglePlayer = function() return false end,
            },
            links = {mode = 'native', peers = {{id = '77', login = 'Other'}, peer}},
            OpenSlotMenu = function(self, slot) slotMenu = slot end,
            AddChat = function(self, name, text) chat = text end,
        }, LobbyView)
        function click(x, layout, left)
            menu, slotMenu, requested, chat = nil, nil, nil, nil
            local row = MakeSlotRow(view, {}, 2, layout or 'wide')
            row.player = players[2]
            return row:hit({Type = 'ButtonPress', MouseX = x, Modifiers = {Left = left, Right = not left}})
        end
      )"
      );
    }
  };
} // namespace

TEST_F(
  RoomView,
  LagTestSharesTheNetworkHeadingAndSwitchesWithClassicView
)
{
  Run(R"(
    local ui = import('')
    local function edge()
        return setmetatable({Set = function(self, fn) self.get = fn end}, {__call = function(self) return self.get() end})
    end
    local column = {Right = function() return 800 end}
    local caption = {Right = function() return 100 end}
    local width = 200
    local note = {Left = edge(), Right = edge(), TextAdvance = function() return width end}
    local classic = {OnClick = function() opened = true end}
    local button
    function ui.Button(parent, label, click)
        assert(parent == column and label == 'Lag Test')
        button = {Right = edge(), Left = function() return button.Right() - 150 end, click = click}
        return button
    end
    function ui.SetVisible(control, visible) control.visible = visible end
    view.root, view.backButton, view.networkNote, view.Refresh = {}, {}, note, function() end
    view:PlaceNetworkNote(column, caption, nil)
    assert(not button and note.Right() == 800)
    view:PlaceNetworkNote(column, caption, classic)
    assert(button.Right() == 800 and note.Right() == 626 and note.Left() == 425)
    width = 700
    assert(note.Left() == 172)
    view:SetClassic(false)
    assert(view.root.visible and not classic.visible)
    button.click()
    assert(opened)
    view:SetClassic(true)
    assert(not view.root.visible and classic.visible)
  )");
}

TEST_F(
  RoomView,
  TheBindingTakesOnlyAWholeTextId
)
{
  // The binding lives in the client's UI sources; the Linux sim-only test build has no such form.
  moho::CScrLuaInitForm* found = nullptr;
  for (auto* form = moho::SCR_UserLuaInitSet().mForms; form; form = form->mNextInSet) {
    if (form->mName && std::string_view(form->mName) == "ScfaNet_ReconnectPeer") {
      found = form;
      break;
    }
  }
  if (found == nullptr) {
    GTEST_SKIP() << "ScfaNet_ReconnectPeer is not linked into this build";
  }
  found->Run(&state);
  // No live peer: a well-formed ID asks and gets no link; the rest never reach the links.
  Run(R"(
    assert(ScfaNet_ReconnectPeer('42') == false)
    assert(ScfaNet_ReconnectPeer('42x') == false)
    assert(ScfaNet_ReconnectPeer('-1') == false)
    assert(ScfaNet_ReconnectPeer(42) == false)
  )");
}

TEST_F(
  RoomView,
  OnlyReconnectsTheSelectedPeer
)
{
  // Requests are recorded instead of starting a network session.
  Run(R"(
    function ScfaNet_ReconnectPeer(id) requested = id; return true end
    local function check(layout, label)
        assert(view:LinkOf(players[2]) == label)
        assert(click(190, layout) and not slotMenu and not requested)
        assert(menu.items[1][1] == 'Reconnect')
        menu.pick(menu.items[1])
        assert(requested == '42')
        assert(string.find(chat, 'we wait for their next offer', 1, true))
        now = now + 15
    end
    check('wide', 'direct')
    -- The full client's ScfaNet_Links can come from NetDetailsLua instead of NetLinksLua.
    view.links.mode, view.links.links = 'peer', 'native'
    peer.path = 'direct'
    check('wide', 'direct')
    peer.path = 'relayed'
    check('wide', 'relay')
    view.links.mode, view.links.links = 'native', nil
    peer.path, peer.remoteType = nil, 'relay'
    check('narrow', 'relay')
    peer.connected = false
    check('wide', 'linking')
    -- A native link the engine dropped reports 'disconnected' (netlink LinkStateName has no failed state).
    assert(string.find(chat, 'Reconnect requested for Guest', 1, true))
    peer.state = 'disconnected'
    check('wide', 'linking')
    assert(string.find(chat, 'Guest is disconnected.', 1, true))
    assert(click(100))
    players[2] = {Human = true, OwnerID = 77, PlayerName = 'Other'}
    menu.pick(menu.items[1])
    assert(not requested)
  )");
}

TEST_F(
  RoomView,
  OnlySuccessfulRequestsStartACooldownForThatPeer
)
{
  Run(R"(
    function ScfaNet_ReconnectPeer(id) requested = id; return accepted end
    local function retry()
        assert(click(100) and menu)
        menu.pick(menu.items[1])
    end
    accepted = false
    retry()
    assert(requested == '42' and chat == 'That player link is no longer available.')
    accepted = true
    retry()
    assert(requested == '42')
    now = now + 14.5
    peer.connected = false
    retry()
    assert(not requested and chat == 'Wait 1 s before retrying Guest.')
    local guest = players[2]
    players[2] = {Human = true, OwnerID = 77, PlayerName = 'Other'}
    retry()
    assert(requested == '77')
    players[2] = guest
    now = now + 0.5
    retry()
    assert(requested == '42')
  )");
}

TEST_F(
  RoomView,
  AReplacedPeerWithTheSameNameCannotReceiveAStaleClick
)
{
  Run(R"(
    function ScfaNet_ReconnectPeer(id) error('unexpected reconnect') end
    assert(click(100) and menu)
    peer.id = '43'
    menu.pick(menu.items[1])
    assert(chat == 'That player link is no longer available.')
  )");
}

TEST_F(
  RoomView,
  RatingSortWaitsForPointerAndSlotMenu
)
{
  Run(R"(
    function IsDestroyed(menu) return menu.closed end
    view.rows, view.rowsEnd, view.frameHeight, view.layout = {}, import('').Panel(), 900, 'wide'
    view.api.NumSlots = function() return 2 end
    view.api.RatedSlotOrder = function() return {{slot = 2}, {slot = 1}} end
    view.PaintSlot = function(self, row) row.player = players[row.slot] end
    view:RefreshRows()
    local guest = view.rows[2]
    guest:hit({Type = 'MouseEnter'})
    players[1] = {Human = true, OwnerID = 1, PlayerName = 'Host', PL = 1800}
    view.api.RatedSlotOrder = function() return {{slot = 1}, {slot = 2}} end
    view:RefreshRows()
    assert(guest.displayPosition == 1 and guest.player == players[2])
    assert(view.rows[1].player == players[1])
    guest:hit({Type = 'MouseExit'})
    view:RefreshRows()
    assert(guest.displayPosition == 2)
    guest.overPart = 'team'
    view.api.RatedSlotOrder = function() return {{slot = 2}, {slot = 1}} end
    view:RefreshRows()
    assert(guest.displayPosition == 2)
    view.slotMenu = {}
    guest.overPart = nil
    view:RefreshRows()
    assert(guest.displayPosition == 2)
    view.slotMenu.closed = true
    view:RefreshRows()
    assert(guest.displayPosition == 1)
  )");
}

TEST_F(
  RoomView,
  RatingChangesMoveRowsButKeepLinkActionsOnTheirOriginalSlot
)
{
  Run(R"(
    view.rows, view.rowsEnd, view.frameHeight, view.layout = {}, import('').Panel(), 900, 'wide'
    view.api.NumSlots = function() return 2 end
    view.api.RatedSlotOrder = function() return {{slot = 2}, {slot = 1}} end
    view.PaintSlot = function(self, row) row.player = players[row.slot] end
    view:RefreshRows()
    local guest = view.rows[2]
    assert(guest.displayPosition == 1 and view.rows[1].displayPosition == 2)
    function ScfaNet_ReconnectPeer(id) requested = id; return true end
    assert(guest:hit({Type = 'ButtonPress', MouseX = 110, Modifiers = {Right = true}}))
    view.api.RatedSlotOrder = function() return {{slot = 1}, {slot = 2}} end
    view:RefreshRows()
    assert(view.rows[2] == guest and guest.displayPosition == 2 and guest.slot == 2)
    menu.pick(menu.items[1])
    assert(requested == '42')
  )");
}

TEST_F(
  RoomView,
  OtherClicksKeepSlotBehaviour
)
{
  Run(R"(
    function ScfaNet_ReconnectPeer(id) error('unexpected reconnect') end
    assert(not click(100, 'wide', true) and not slotMenu)
    local function slotClick(x, layout)
        assert(click(x, layout) and slotMenu == 2 and not menu)
    end
    slotClick(99)
    slotClick(216)
    slotClick(100, 'compact')
    view.links.peers[2] = nil
    slotClick(100)
    view.links.peers[2] = peer
    view.links.mode = 'adapter'
    slotClick(100)
    view.links.mode, view.links.links = 'peer', 'adapter'
    slotClick(100)
    view.links.mode, view.links.links = 'server', 'native'
    slotClick(100)
    view.links.mode, view.links.links = 'native', nil
    players[2].Human = false
    slotClick(100)
    players[2].Human, players[2].OwnerID = true, 1
    slotClick(100)
    players[2] = nil
    slotClick(100)
  )");
}
