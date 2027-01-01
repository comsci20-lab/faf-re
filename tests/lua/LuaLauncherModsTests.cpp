// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The launcher's Mods, Maps, Units and Events pages without a window.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLauncherMods : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/modspage.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      LoadLauncherLang();
      Run(
        R"(
        function LOG() end
        theme = { Colors = {}, Scale = function(n) return n end, Upper = launcherLang.Upper }
        widgets, layout, ui = {}, {}, {}
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then return theme end
          if path == '/scfa/modules/lua/ui/launcher/widgets.lua' then return widgets end
          if path == '/lua/maui/layouthelpers.lua' then return layout end
          if path == '/scfa/modules/lua/ui/launcher/upload.lua' then return _G end
          if path == '/scfa/modules/lua/ui/core/ui.lua' then return ui end
          if path == '/scfa/modules/lua/ui/launcher/switchmod.lua' then return switchMod end
          if path == '/scfa/modules/lua/ui/launcher/joinobserve.lua' then return { Clear = noop } end
          return {}
        end
        installed = {
          ['uid-hud'] = { name = 'Supreme HUD', author = 'Ann', ui_only = true },
          ['uid-eco'] = { name = 'eco manager', author = 'Bo', ui_only = true },
          ['uid-bal'] = { name = 'Balance Patch', author = 'Ann', ui_only = false },
          ['uid-new'] = { name = 'New Units', author = 'Cy' },
        }
        function Names(modType, filter)
          local names = {}
          for _, mod in InstalledMatching(installed, modType, filter) do
            table.insert(names, mod.name .. '=' .. mod.key)
          end
          return table.concat(names, ',')
        end)"
      );
      Run(source);
    }

    /**
     * One visible card. The pages keep their own refresh, selection and filter logic.
     */
    void BuildPage(
      const char* page
    )
    {
      Run(R"(
        function noop() end
        function identity(x) return x end
        local edge = setmetatable({ Set = noop }, { __call = function() return 1 end })
        text, first = '', 0
        function Control()
          return setmetatable({ Left = edge, Right = edge, Top = edge, Bottom = edge, Depth = edge,
            Width = edge, Height = edge, items = {}, over = false, count = false,
            edit = { GetText = function() return text end, SetText = noop } },
            { __index = function() return noop end })
        end
        setmetatable(layout, { __index = function() return noop end })
        setmetatable(theme, { __index = function() return Control end })
        theme.Low, theme.Clicks = function() return false end, identity
        theme.SetText, theme.SetColor, theme.SetVisible = noop, noop, noop
        setmetatable(widgets, { __index = function() return Control end })
        function widgets.ListAndDetails() return Control(), Control() end
        function widgets.LocalScenario() return false end
        function widgets.CardList()
          local cards = Control()
          function cards:Fit() return first, 1, noop end
          return cards
        end
        function widgets.VirtualList(parent, columns)
          local list = Control()
          list.columns = columns
          function list:SetItems(items) self.items = items end
          return list
        end
        LOC, Bitmap, Group, UIFile = identity, Control, Control, identity
        local previous = import
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          if path == '/lua/maui/layouthelpers.lua' or string.find(path, '/launcher/', 1, true) then
            return previous(path)
          end
          return _G
        end
      )");
      std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/" + page, std::ios::binary);
      ASSERT_TRUE(in.good());
      Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
      Run("launcher = {} view = Build(launcher, Control())");
    }
  };

  TEST_F(
    LuaLauncherMods,
    RefreshSharesOneModSelectionAndInvalidatesChangedSortKeys
  )
  {
    BuildPage("modspage.lua");
    Run(R"(
      for uid, mod in installed do mod.uid = uid end
      reads, active = 0, {}
      function AllMods() return installed end
      function GetSelectedMods() reads = reads + 1 return active end
      FafLibrary_InstallMod = noop
      view.body.SetContent = noop
      view:Refresh()
      list = view.localList
      rows = list.items
      on = list.columns[5][3]
      for _, item in rows do on(item) end
      view:Refresh()
    )");
    EXPECT_TRUE(Bool("return reads == 2 and rows == list.items"));
    Run("active['uid-bal'] = true view:Refresh()");
    EXPECT_TRUE(Bool("return rows ~= list.items and on(list.items[1]) == 'On'"));
    Run("text = 'ann' view:Refresh()");
    EXPECT_EQ(Num("return table.getn(list.items)"), 2);
    Run("installed['uid-bal'].author = 'Other' view:Refresh()");
    EXPECT_EQ(Num("return table.getn(list.items)"), 1);
    Run("installed['uid-hud'] = nil installed.other = {uid='other',name='Ann'} view:Refresh()");
    EXPECT_EQ(Str("return list.items[1].key"), "other");
  }

  /**
   * A LAN game's lobby opens on the files the game is for: the launcher goes to those first and comes back to it.
   */
  TEST_F(
    LuaLauncherMods,
    ALanGameOpensOnTheFilesItIsFor
  )
  {
    Run(R"(
      loaded = 'faf'
      function FafOnline_Status() return { loadedMod = loaded } end
      function GetFromCurrentProfile() return '/maps/plain/plain_scenario.lua' end
      switchMod = { ModForMaps = function(status) return status.loadedMod == 'coop' and 'faf' or status.loadedMod end }
    )");
    BuildPage("lanpage.lua");
    Run(R"(
      function LoadScenario() return { type = lastType or 'skirmish' } end
      function EnumerateSkirmishScenarios() return missions end
      defaultScenario = '/maps/first/first_scenario.lua'
      function view:PlayerName() return 'Ann' end
      lobby = { CreateLobby = noop, JoinGame = function(address) opened = 'join ' .. address end,
        HostGame = function(title, map) opened = 'host ' .. title .. ' ' .. map end }
      function view:OpenLobby(what, start) start(lobby) end
      function launcher:RestartOn(mod, action)
        if missing then return false, missing end
        asked, kept = mod, action
        return true
      end
      view:Join({ Address = '192.0.2.2:16010', ScfaMod = 'coop' }, false)
    )");
    EXPECT_EQ(Str("return asked"), "coop");
    EXPECT_TRUE(Bool("return opened == nil"));
    // Without co-op's files the page says so, and nothing is left for them: no menu battle, no lobby.
    Run("asked, missing = nil, 'not on this computer' view:Join({ Address = '192.0.2.2:16010', ScfaMod = 'coop' })");
    EXPECT_TRUE(Bool("return asked == nil and opened == nil and string.find(view.statusText, missing) ~= nil"));
    Run("missing = nil");
    // Back on co-op's files (Launcher:Resume) it joins; a game that says nothing is a usual one.
    Run("asked, loaded = nil, 'coop' view:Play(kept)");
    EXPECT_EQ(Str("return opened"), "join 192.0.2.2:16010");
    Run("opened = nil view:Join({ Address = '192.0.2.3:16010' }, false)");
    EXPECT_EQ(Str("return asked"), "faf");
    EXPECT_TRUE(Bool("return opened == nil"));
    // The network can name co-op and nothing else.
    Run("asked = nil view:Join({ Address = '192.0.2.3:16010', ScfaMod = 'nomads' }, false)");
    EXPECT_EQ(Str("return asked"), "faf");
    // A co-op game is hosted on a mission of this computer unless one was played last, whatever that map was.
    Run("missions = { { file = '/maps/raid.v0002/raid_scenario.lua' }, { file = '/maps/z.v0001/z_scenario.lua' } }");
    const std::string host =
      "view:Play({ kind = 'lan', mod = 'coop', host = true, name = 'Ann', title = 'Ours', port = 0 })";
    Run(host);
    EXPECT_EQ(Str("return opened"), "host Ours /maps/raid.v0002/raid_scenario.lua");
    Run("lastType = 'campaign_coop' " + host);
    EXPECT_EQ(Str("return opened"), "host Ours /maps/plain/plain_scenario.lua");
    Run("lastType, missions = nil, {} " + host); // none here: the lobby says that the map is missing
    EXPECT_EQ(Str("return opened"), "host Ours /maps/first/first_scenario.lua");
    Run("loaded, asked = 'faf', nil view:Play({ mod = 'faf', host = true, name = 'Ann', title = 'Ours', port = 0 })");
    EXPECT_EQ(Str("return opened"), "host Ours /maps/plain/plain_scenario.lua");
    EXPECT_TRUE(Bool("return asked == nil"));
  }

  TEST_F(
    LuaLauncherMods,
    MapFilterFollowsRescanAndCardsSharePendingThumbnail
  )
  {
    BuildPage("mapspage.lua");
    Run(R"(
      scenarios = { { file = '/maps/a/a.lua', name = 'Gap' } }
      function EnumerateSkirmishScenarios() return scenarios end
      text = 'GAP'
      rows = view:Items()
    )");
    EXPECT_TRUE(Bool("return rows == view:Items() and table.getn(rows) == 1"));
    Run("scenarios = {} view.localMaps = nil");
    EXPECT_EQ(Num("return table.getn(view:Items())"), 0);
    Run(R"(
      calls, done = 0, false
      function FafLibrary_Thumbnail(url)
        calls = calls + 1
        if mounted then return 'preview.dds' end
        return nil, 7
      end
      function FafLibrary_Job() return {state = done and 'done' or 'working'} end
      function FafLibrary_MountThumbnails() mounted = true end
      map = { key = 'a', thumbnail = 'image', folder = 'a', size = '', name = 'a', players = 2, author = '', played = 1 }
      view.tab, view.vault, view.chosen = 'vault', {map}, map
      view:Refresh() view:Refresh()
    )");
    EXPECT_EQ(Num("return calls"), 1);
    Run("done = true view:Refresh() view:Refresh() view:Refresh()");
    EXPECT_TRUE(Bool("return calls == 2 and view.shownBig == 'preview.dds' and not view:ThumbsBusy()"));
  }

  /**
   * Host on the Maps page asks where the game runs, Host on the Co-op page whether it runs over Steam.
   */
  TEST_F(
    LuaLauncherMods,
    TheMapsAndCoopPagesOfferSteamToo
  )
  {
    BuildPage("mapspage.lua");
    Run(R"(
      view.Paint = noop
      function launcher:OpenHostDialog(opts) opened = opts end
      view.chosen = { folder = 'raid.v0002', name = 'Raid' }
      view:Host()
    )");
    EXPECT_TRUE(Bool("return opened.map == 'raid.v0002' and not view.hosting"));
    EXPECT_EQ(Str("return opened.title"), "My game on Raid");
    Run("launcher.lastStatus = { login = 'Ann' } view:Host()");
    EXPECT_EQ(Str("return opened.title"), "Ann's game on Raid");
    Run("opened.onHosted('Raid')");
    EXPECT_TRUE(Bool("return view.hosting and view.statusText == 'Hosting a game on Raid...'"));

    Run(R"(
      function Palette() return { glow = '', core = '', dim = '', soft = '' } end
      function Create() return Control().Left end
      Badge, GetFromCurrentProfile = Control, noop
      function theme.Panel() local panel = Control() panel.sign = false return panel end
      local pages = import
      function import(path)
        return path == '/scfa/modules/lua/ui/launcher/gamecards.lua' and
          setmetatable({}, { __index = function() return Control end }) or pages(path)
      end
    )");
    BuildPage("coop.lua");
    Run(R"(
      view.Paint, view.hostButton = noop, {}
      function widgets.LocalScenario() return true end
      function widgets.Dropdown(anchor, items, pick) menu = { items = items, pick = pick } end
      function launcher:CanHostOverSteam() return steam end
      function launcher:HostRequest(request) sent = request return true end
      view.chosen = { folder = 'coop_a', name = 'Landing' }
      view:AskPlace()
    )");
    EXPECT_TRUE(Bool("return menu == nil and sent.map == 'coop_a' and sent.steam == nil")) << "without Steam: at once";
    Run("steam, sent = true, nil view:AskPlace()");
    EXPECT_TRUE(Bool("return sent == nil and table.getn(menu.items) == 2"));
    Run("menu.pick(menu.items[2])");
    EXPECT_TRUE(Bool("return sent.steam == true and sent.mod == 'coop'"));
    Run("menu.pick(menu.items[1])");
    EXPECT_TRUE(Bool("return sent.steam == nil"));
  }

  TEST_F(
    LuaLauncherMods,
    UnitPicturesFollowVisibleTilesAndSelection
  )
  {
    BuildPage("unitspage.lua");
    Run(R"(
      pictures, checks = 0, 0
      function DiskGetFileInfo() checks = checks + 1 return true end
      function GetImagePath(bp) pictures = pictures + 1 return bp.ID end
      function GetEconomyStats() return {} end
      function GetWeaponsStats() return {} end
      function GetBlueprintsList()
        local units = {}
        for i = 1, 4 do
          units[i] = {ID = 'u' .. i, Type = 'LAND', Faction = 'UEF', Tech = 'T1', General = {Icon = 'land'}}
        end
        return {All = units}
      end
      view:Loaded(_G)
      view:Refresh()
    )");
    EXPECT_TRUE(Bool("return pictures == 1 and view.chosen.icon == 'u1'"));
    Run("first = 1 view:Refresh()");
    EXPECT_TRUE(Bool("return pictures == 2 and checks == 1 and view.tiles[1].shownIcon == 'u2'"));
    Run("first = 0 text = 'u4' view:Filter() text = '' view:Filter()");
    EXPECT_TRUE(Bool("return pictures == 3 and view.chosen.id == 'u4' and view.shownIcon == 'u4'"));
  }

  TEST_F(
    LuaLauncherMods,
    PreloadedCalendarRequestsEventsOnlyOnFirstRefresh
  )
  {
    Run(R"(
      requests = 0
      function FafLibrary_Events() requests = requests + 1 return 1 end
      function FafLibrary_Job() return { state = 'working' } end
    )");
    BuildPage("eventspage.lua");
    EXPECT_EQ(Num("return requests"), 0);
    Run("view:Refresh() view:Refresh()");
    EXPECT_EQ(Num("return requests"), 1);
  }

  TEST_F(
    LuaLauncherMods,
    CalendarAllocatesOnlyDisplayedEventsAndReusesItsCells
  )
  {
    BuildPage("eventspage.lua");
    EXPECT_EQ(Num("return table.getn(view.cells)"), 0);
    Run(R"(
      events = 10
      function view:Occurrences(day)
        local list = {}
        for i = 1, events do
          list[i] = { day = day, key = 'k' .. i, entry = { category = 'other', title = 'Event', host = '' } }
        end
        return list
      end
      view.mode = 'week' view:Paint()
      chips = view.cells[1].chips
      firstChip = chips[1]
    )");
    EXPECT_TRUE(Bool("return table.getn(view.cells) == 7 and table.getn(chips) == 8"));
    EXPECT_EQ(Num("return table.getn(view.cells[2].chips)"), 0);
    Run("view.mode = 'month' view:Paint()");
    EXPECT_TRUE(
      Bool("return table.getn(view.cells) == 42 and chips[3].occurrence and not rawget(chips[4], 'occurrence')")
    );
    Run("events = 0 view:Paint()");
    EXPECT_TRUE(Bool("return not rawget(firstChip, 'occurrence')"));
    Run("events = 1 view.mode = 'week' view:Paint()");
    EXPECT_TRUE(Bool("return view.cells[1].chips[1] == firstChip and firstChip.occurrence.key == 'k1'"));
  }

  TEST_F(
    LuaLauncherMods,
    SubmissionsIncludeNewLocalModsAndExcludeInvalidFolders
  )
  {
    Run(R"(
      mods = {
        a = { name = 'HUD', location = '/mods/New HUD/', author = 'Creator' },
        b = { name = 'AI', location = '/mods/Bot' },
        c = { location = '/maps/Other' }, d = { location = '/mods/..' },
        e = { location = '/mods/folder/sub' }, f = { location = '/mods/..\\other' },
        g = { location = '/mods/C:disk' }, h = {},
      }
      rows = SubmissionList(mods, '')
    )");
    ASSERT_EQ(Num("return table.getn(rows)"), 2);
    EXPECT_EQ(Str("return rows[1].folder"), "Bot");
    EXPECT_EQ(Str("return rows[2].folder"), "New HUD");
    EXPECT_EQ(Str("return SubmissionList(mods, 'new hud')[1].key"), "a");
    EXPECT_EQ(Str("return SubmissionList(mods, 'CREATOR')[1].key"), "a");
    EXPECT_EQ(Num("return table.getn(SubmissionList(mods, 'other'))"), 0);
  }

  TEST_F(
    LuaLauncherMods,
    OnlyAnExplicitSignedInConfirmationSubmitsTheSelectedFolder
  )
  {
    std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/upload.lua", std::ios::binary);
    ASSERT_TRUE(in.good());
    Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    Run(R"(
      local function Noop() end
      local edge = { Set = Noop }
      local function Control()
        return { Left = edge, Right = edge, Top = edge, Bottom = edge, Width = edge, Height = edge,
                 Destroy = Noop, SetNeedsFrameUpdate = Noop, SetLabel = Noop, SetText = Noop,
                 OnChange = function(self, fn) filter = fn end,
                 SetEnabled = function(self, enabled) self.enabled = enabled end }
      end
      setmetatable(layout, { __index = function() return Noop end })
      theme.Title, theme.Cell, theme.Text, theme.TextField, theme.Paragraph = Control, Control, Control, Control, Control
      theme.SetText, theme.SetColor, theme.SizeFromEdges = Noop, Noop, Noop
      buttons = {}
      function theme.Button(parent, label, click)
        local button = Control()
        button.click = click
        buttons[label] = button
        return button
      end
      function widgets.Modal() local cover = Control() cover.panel = Control() return cover end
      function ui.Dialog(root, spec)
        local nodes = {}
        for _, child in spec.children do
          nodes[child.id] = child[1] == 'button' and theme.Button(nil, child.label, child.onClick) or Control()
        end
        return Control(), { nodes = nodes }
      end
      widgets.ModIcon = Noop
      function widgets.VirtualList(parent, columns, pick)
        list = Control()
        function list:SetItems(items) self.items = items end
        function list:Selected() if self.selectedKey then return self.items[1] end end
        function list:Select() self.selectedKey = self.items[1].key pick(self.items[1], false) end
        return list
      end
      calls = 0
      function FafLibrary_ModsFolder() return 'Mods' end
      function FafLibrary_Upload(request) calls = calls + 1 sent = request return 3 end
      function FafLibrary_Job(id)
        if calls == 1 then
          return { state = 'failed', message = 'HTTP 403. Sign out of FAF and sign back in to allow mod uploads.' }
        end
        return { state = 'done' }
      end
      launcher = { lastStatus = {} }
      ChooseMod(launcher, { uid = { name = 'New mod', version = 1, location = '/mods/MyFolder' } })
      list:Select()
      filter('hidden')
    )");
    EXPECT_TRUE(Bool("return not buttons.Review.enabled and not list:Selected()"));
    Run("filter('new') list:Select() buttons.Review.click() dialog = Current() dialog:Upload()");
    EXPECT_TRUE(Bool("return calls == 0 and not buttons.Upload.enabled and dialog.subject.version == 1"));
    Run("launcher.lastStatus = { lobby = 'signedin', login = 'Author' } dialog:Poll()");
    EXPECT_TRUE(Bool("return calls == 0 and buttons.Upload.enabled"));
    Run("buttons.Upload.click() dialog:Upload() dialog:Poll() dialog:Poll()");
    EXPECT_TRUE(Bool("return calls == 1 and not dialog.done and buttons.Upload.enabled"));
    EXPECT_EQ(
      Str("return dialog.statusText"), "Not uploaded: HTTP 403. Sign out of FAF and sign back in to allow mod uploads."
    );
    Run("buttons.Upload.click() dialog:Upload() dialog:Poll() dialog:Upload()");
    EXPECT_TRUE(Bool("return calls == 2 and dialog.done and not buttons.Upload.enabled"));
    EXPECT_EQ(Str("return sent.kind .. '/' .. sent.folder"), "mod/MyFolder");
    EXPECT_TRUE(Bool("return not sent.newUid and not sent.newVersion and not sent.publishedName"));

    Run(R"(
      previews = 0
      function FafLibrary_PreviewModUpdate(request)
        previews = previews + 1
        source = request
        return 10
      end
      plan = { name = 'Published Name', uploader = 'Author', uid = 'fresh', published = 2, version = 7 }
      function FafLibrary_Job(id)
        if id == 10 then return lookup end
        return { state = 'done' }
      end
      ChooseMod(launcher, { old = { name = 'localName', version = 7, location = '/mods/MyFolder' } })
      list:Select()
      buttons.Review.click()
      dialog = Current()
      update = buttons['Upload New Version']
      lookup = { state = 'working' }
      update.click() update.click() dialog:Poll() dialog:Upload()
    )");
    EXPECT_TRUE(Bool("return previews == 1 and calls == 2 and not buttons.Upload.enabled and not update.enabled"));
    EXPECT_TRUE(Bool("return source.uid == 'old' and source.version == 7"));
    Run("lookup = { state = 'failed', message = 'No match' } dialog:Poll()");
    EXPECT_TRUE(Bool("return not dialog.plan and update.enabled and calls == 2"));
    Run("lookup = { state = 'done', data = plan } update.click() dialog:Poll()");
    EXPECT_TRUE(Bool("return calls == 2 and dialog.plan == plan and buttons.Upload.enabled"));
    Run("launcher.lastStatus.login = 'Other' dialog:Upload() dialog:Poll() update.click() dialog:Poll()");
    EXPECT_TRUE(Bool("return not dialog.plan and calls == 2"));
    Run("launcher.lastStatus.login = 'Author' dialog:Poll() update.click() dialog:Poll() update.click()");
    EXPECT_TRUE(Bool("return not dialog.plan and calls == 2"));
    Run("update.click() dialog:Poll() buttons.Upload.click() buttons.Upload.click() dialog:Poll()");
    EXPECT_TRUE(Bool("return calls == 3 and dialog.done and not update.enabled and not buttons.Upload.enabled"));
    EXPECT_TRUE(Bool("return sent.sourceUid == 'old' and sent.sourceVersion == 7 and sent.newVersion == 7"));
    EXPECT_TRUE(Bool("return sent.publishedName == 'Published Name' and sent.newUid == 'fresh'"));
  }

  TEST_F(
    LuaLauncherMods,
    AllListsEveryInstalledModByNameWhateverItsCase
  )
  {
    EXPECT_EQ(
      Str("return Names('', '')"), "Balance Patch=uid-bal,eco manager=uid-eco,New Units=uid-new,Supreme HUD=uid-hud"
    );
  }

  TEST_F(
    LuaLauncherMods,
    UiAndSimSplitByUiOnlyAndAModWithoutTheFieldIsSim
  )
  {
    EXPECT_EQ(Str("return Names('UI', '')"), "eco manager=uid-eco,Supreme HUD=uid-hud");
    EXPECT_EQ(Str("return Names('SIM', '')"), "Balance Patch=uid-bal,New Units=uid-new");
  }

  TEST_F(
    LuaLauncherMods,
    TheSearchMatchesNameOrAuthorWithinTheType
  )
  {
    EXPECT_EQ(Str("return Names('', 'ann')"), "Balance Patch=uid-bal,Supreme HUD=uid-hud");
    EXPECT_EQ(Str("return Names('UI', 'ann')"), "Supreme HUD=uid-hud");
    EXPECT_EQ(Str("return Names('SIM', 'units')"), "New Units=uid-new");
    EXPECT_EQ(Str("return Names('UI', 'units')"), "");
  }
} // namespace
