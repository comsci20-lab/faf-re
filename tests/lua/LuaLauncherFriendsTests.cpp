// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Where the player's friends are in the launcher's list of games: the mark with their number on a game's tile
// (data/scfa/modules/lua/ui/launcher/launcher.lua) and in its row, and each friend's in the details and on the card
// under the mouse (gamecards.lua). The checks are appended to the modules' source so they reach its local functions.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLauncherFriends : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      LoadLauncherLang();
      Run(R"LUA(
        function LOG() end
        function GetSystemTimeSeconds() return 0 end
        function DiskGetFileInfo() return false end
        -- A control: edges that can be set and read, the pieces made in it, and methods that do nothing.
        local function Edge()
          local value = 0
          return setmetatable({ Set = function(_, to) value = to end }, { __call = function()
            return type(value) == 'number' and value or value()
          end })
        end
        function Control(parent, kind, text, color)
          local control = setmetatable({ kind = kind, shown = text, color = color, pieces = {} }, {
            __index = function(_, key) return string.find(key, '^%u') and function() end or nil end
          })
          for _, edge in { 'Left', 'Right', 'Top', 'Bottom', 'Width', 'Height', 'Depth' } do
            control[edge] = Edge()
          end
          control.SetText = function(self, words) self.shown = words end
          control.SetTag = function(self, words) self.shown = words end
          if parent and parent.pieces then table.insert(parent.pieces, control) end
          return control
        end
        local function Made(kind) return function(parent) return Control(parent, kind) end end
        theme = {
          Colors = { text = 'text', good = 'good', clear = 'clear' }, TeamColors = { 'team1', 'team2' },
          Scale = function(n) return n end, Low = function() return false end, Touch = function() return false end,
          Upper = launcherLang.Upper, Clicks = function(text) return text end,
          HoverOn = function(color) return color end, Brackets = function() return {} end,
          SetVisible = function(control, visible) control.visible = visible end,
          SetText = function(control, text) control.shown = text end,
          SetColor = function(control, color) control.color = color end,
          Panel = Made('panel'), Rect = Made('rect'), Button = Made('button'), Tag = Made('tag'), Caption = Made('caption'),
          Text = function(parent, text, _, color) return Control(parent, 'text', text, color) end,
          Cell = function(parent, _, color) return Control(parent, 'text', '', color) end,
          Icon = function(parent, name, _, color) return Control(parent, name, nil, color) end,
          IconTexture = function(name, _, color) return name .. ' ' .. color end,
          SizeFromEdges = function() end, Paintable = function() end, WheelArea = function() end,
        }
        widgets = {
          LocalScenario = function() return false end, MapTitle = function(map) return map end,
          MapPicture = function(frame) frame.SetMap = function(self, map) self.map = map end end,
          ScrollContent = Made('content'), ScrollMark = Made('mark'), PlayerTag = Made('player'),
          RowScroller = function() return { SyncPaint = function() end } end,
          Thumbnail = function(parent)
            local image = Control(parent, 'thumbnail')
            image.ShowPath = function(self, path) self.path = path end
            return image
          end,
        }
        local layout = setmetatable({}, { __index = function() return function() end end })
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then return theme end
          if path == '/scfa/modules/lua/ui/launcher/widgets.lua' then return widgets end
          if path == '/scfa/modules/lua/ui/launcher/gamecards.lua' then return gamecards end
          if path == '/lua/maui/layouthelpers.lua' then return layout end
          if path == '/lua/maui/group.lua' then return { Group = Made('group') } end
          if path == '/lua/maui/bitmap.lua' then return { Bitmap = Made('bitmap') } end
          if path == '/lua/mods.lua' then return { AllMods = function() return {} end } end
          return { UIFile = function(file) return file end }
        end
        -- Ann plays and Cid watches: two friends. Bob is a stranger.
        function Game(friends, visibility)
          return { key = 'faf:1', uid = '1', source = 'faf', title = 'A game', map = 'scmp_009', host = 'Bob', state = 'open',
            featuredMod = 'faf', visibility = visibility or 'public', players = 3, maxPlayers = 4, simMods = 0, mods = {},
            teams = {
              { team = '2', players = { { login = 'Ann', rating = 900, friend = friends },
                { login = 'Bob', rating = 800, friend = false } } },
              { team = '-1', players = { { login = 'Cid', friend = friends } } },
            } }
        end
        -- The piece of `control` that shows `text`, and the one made before it.
        function Piece(control, text)
          for i, piece in control.pieces do
            if piece.shown == text then return piece, control.pieces[i - 1] end
          end
        end
      )LUA");
      LoadModule("gamecards", std::string(SCFA_LAUNCHER_LUA_DIR) + "/gamecards.lua");
    }

    /** Runs the launcher's source with `checks` after it. */
    void RunInLauncher(
      const std::string& checks
    )
    {
      std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/launcher.lua", std::ios::binary);
      ASSERT_TRUE(in.good());
      Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()} + checks);
    }
  };

  TEST_F(
    LuaLauncherFriends,
    MapPreviewFollowsTheGameWhenAListRowIsReused
  )
  {
    RunInLauncher(R"LUA(
      local plain = MakeRow(Control(), {})
      local row = MakeRow(Control(), {}, 38)
      assert(not plain.preview and row.preview)
      assert(row.source.Left() == plain.source.Left() + 38)
      local game = Game(true)
      row:Bind(game)
      assert(row.preview.map == 'scmp_009')
      game.map = 'scmp_001'
      row:Bind(game)
      assert(row.preview.map == 'scmp_001')
      row:Bind(nil)
      assert(row.preview.map == '' and not row.visible)
    )LUA");
  }

  TEST_F(
    LuaLauncherFriends,
    ATileAndARowShowHowManyFriendsAreInside
  )
  {
    RunInLauncher(R"LUA(
      for _, make in { MakeTile, MakeRow } do
        local cell = make(Control(), {})
        cell:Bind(Game(true))
        assert(cell.friends.visible, 'no mark')
        assert(cell.friends.pieces[1].kind == 'userCheck' and cell.friends.pieces[1].color == 'good')
        assert(cell.friends.pieces[2].shown == '2')
        cell:Bind(Game(false)) -- the cell shows another game now, or a friend is one no longer
        assert(cell.friends.visible == false, 'a mark without friends')
        cell:Bind(Game(true))
        assert(cell.friends.visible)
      end

      -- In a row the title makes room for the mark, and takes it back.
      local row = MakeRow(Control(), {})
      row:Bind(Game(false))
      local alone = row.title.Left()
      row.friends.Width:Set(40)
      row.friends.Right:Set(function() return row.friends.Left() + 40 end)
      row:Bind(Game(true))
      assert(row.title.Left() == alone + 35)
      row:Bind(Game(false))
      assert(row.title.Left() == alone)
    )LUA");
  }

  // The tag "Friends" says who may join, the mark who is there.
  TEST_F(
    LuaLauncherFriends,
    AGameOnlyForFriendsHasItsTagAndNoMarkForStrangers
  )
  {
    RunInLauncher(R"LUA(
      local tile = MakeTile(Control(), {})
      local function Tagged() return Piece(tile.tags, 'Friends') ~= nil and Piece(tile.tags, 'Friends').visible end
      tile.tags.Right:Set(300)
      tile:Bind(Game(false, 'friends'))
      assert(Tagged() and not tile.friends.visible)
      tile:Bind(Game(true, 'friends'))
      assert(Tagged() and tile.friends.visible)
      tile:Bind(Game(true))
      assert(not Tagged() and tile.friends.visible)
    )LUA");
  }

  TEST_F(
    LuaLauncherFriends,
    TheCardUnderTheMouseNamesTheFriendsAndFollowsAChange
  )
  {
    Run(R"LUA(
      parent = Control()
      parent.Width:Set(800)
      parent.Bottom:Set(600)
      card = gamecards.HoverCard(parent, {})
      card:Build(Game(true), Control())
      local ann, mark = Piece(card.content, 'Ann')
      assert(ann.color == 'good' and mark.kind == 'userCheck' and ann.Left() == mark.Left() + 22)
      assert(Piece(card.content, 'Cid').color == 'good')
      local bob, before = Piece(card.content, 'Bob')
      assert(bob.color == 'text' and before.kind ~= 'userCheck' and bob.Left() == mark.Left())

      local first = Game(false)
      card:Want(first, Control())
      card.shown = true
      card:Follow({ Game(false) })
      assert(card.shown, 'built again without a change')
      card:Follow({ Game(true) })
      assert(not card.shown, 'the marks of a friend added since are missing')
    )LUA");
  }

  TEST_F(
    LuaLauncherFriends,
    HighlightFollowsThePreferenceAndTheRosterAcrossHoverAndSelection
  )
  {
    RunInLauncher(R"LUA(
      theme.Colors.panel, theme.Colors.selected = 'plain', 'selected'
      theme.HoverOn = function(base) return 'hover ' .. base end
      local row = MakeRow(Control(), {})
      row.SetColors = function(self, fill) self.fill = fill end
      row:Bind(Game(true), false, false, false)
      assert(row.fill == 'plain' and row.friends.visible)
      row:Bind(Game(true), false, false, true)
      local tint = row.fill
      assert(tint and tint ~= 'plain')
      row:SetHover(false, true)
      assert(row.fill == 'hover ' .. tint)
      row:SetHover(true, true)
      assert(row.fill == 'selected')
      row:SetHover(false, false)
      assert(row.fill == tint)
      row:Bind(Game(false, 'friends'), false, false, true)
      assert(row.fill == 'plain')
    )LUA");
  }

  TEST_F(
    LuaLauncherFriends,
    TheDetailsMarkEachFriend
  )
  {
    Run(R"LUA(
      widgets.PlayerTag = function(parent)
        local tag = Control(parent, 'player')
        tag.Set = function(self, player) players[player.login] = { color = player.color, row = parent } end
        return tag
      end
      players = {}
      local launcher = {}
      local panel = gamecards.DetailsPanel(Control(), launcher)
      panel.roster.Height:Set(300)
      panel:ShowGame(Game(true), { loadedMod = 'faf' })
      for _, login in { 'Ann', 'Cid' } do
        assert(players[login].color == 'good')
        assert(players[login].row.thumbnail.path == 'userCheck good')
      end
      assert(players.Bob.color == nil and players.Bob.row.thumbnail.path == nil)
    )LUA");
  }
} // namespace
