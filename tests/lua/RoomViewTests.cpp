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
            return setmetatable({DisableHitTest = function() end}, {__index = function() return prop end})
        end
        local widgets = setmetatable({
            Colors = {}, Scale = function(n) return n * 2 end,
            HitArea = function(c, handler) c.hit = handler; return control() end,
            Dropdown = function(anchor, items, pick) menu = {items = items, pick = pick} end,
        }, {__index = function() return control end})
        function import() return widgets end
      )" +
        source + R"(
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
            AddChat = function() end,
        }, LobbyView)
        function click(x, layout, left)
            menu, slotMenu, requested = nil, nil, nil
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
  OnlyReconnectsTheSelectedPeer
)
{
  for (auto* form = moho::SCR_UserLuaInitSet().mForms; form; form = form->mNextInSet) {
    if (form->mName && std::string_view(form->mName) == "ScfaNet_ReconnectPeer") {
      form->Run(&state);
      break;
    }
  }
  // Real binding, no live peer. Then record requests without starting a network session.
  Run(R"(
    assert(ScfaNet_ReconnectPeer('42') == false)
    assert(ScfaNet_ReconnectPeer('42x') == false)
    function ScfaNet_ReconnectPeer(id) requested = id; return true end
    local function check(layout, label)
        assert(view:LinkOf(players[2]) == label)
        assert(click(190, layout) and not slotMenu and not requested)
        assert(menu.items[1][1] == 'Reconnect')
        menu.pick(menu.items[1])
        assert(requested == '42')
    end
    check('wide', 'direct')
    peer.remoteType = 'relay'
    check('narrow', 'relay')
    peer.connected = false
    check('wide', 'linking')
    peer.state = 'failed'
    check('wide', 'failed')
    assert(click(100))
    players[2] = {Human = true, OwnerID = 77, PlayerName = 'Other'}
    menu.pick(menu.items[1])
    assert(not requested)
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
    view.links.mode = 'native'
    players[2].Human = false
    slotClick(100)
    players[2].Human, players[2].OwnerID = true, 1
    slotClick(100)
    players[2] = nil
    slotClick(100)
  )");
}
