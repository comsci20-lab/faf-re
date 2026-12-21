// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// The launcher's Co-op page (data/scfa/modules/lua/ui/launcher/coop.lua) without a launcher: a mission whose map isn't
// on this computer gets its map before it is hosted, from the mission's own download or else FAF's map vault.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaCoopHost : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/coop.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      // Stand-ins for the engine: a job reports "working" once (half done), then its end state; the map is on this
      // computer once its download is done.
      LoadLauncherLang();
      Run(R"(
        function LOG() end
        function WARN() end
        installed, zips, vault, asked = {}, {}, {}, {}
        local Widgets = { LocalScenario = function(folder) return installed[string.lower(folder)] or false end,
                          ForgetScenario = function() end }
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then
            return { Colors = { bad = 'bad', accent = 'accent' }, Scale = function(n) return n end }
          elseif path == '/scfa/modules/lua/ui/launcher/widgets.lua' then
            return Widgets
          end
          return {}
        end
        function ForkThread(f) f() end
        function WaitSeconds() end
        local jobs = {}
        local function Job(state)
          table.insert(jobs, state)
          return table.getn(jobs)
        end
        function FafLibrary_Job(id)
          local job = jobs[id]
          if job.working then
            job.working = false
            return { state = 'working', total = 10, received = 5 }
          end
          if job.state == 'done' and job.folder then
            installed[string.lower(job.folder)] = true
          end
          return job
        end
        function FafLibrary_Api(path, query)
          table.insert(asked, path .. ' ' .. query.filter)
          local hit = vault[query.filter]
          return Job({ working = true, state = 'done', data = { data = hit and { hit } or {} } })
        end
        function FafLibrary_InstallMap(request)
          local ok = zips[request.url]
          return Job({ working = true, state = ok and 'done' or 'failed', folder = ok and request.name or nil,
                       message = ok and '' or 'HTTP 404' })
        end
        status = { match = 'idle' }
        function FafOnline_Status() return status end
        -- What a host of `mission` said and did: the status lines in order, the missions hosted, still downloading.
        -- With `alone`, it is a start of the mission alone, which is listed as 'alone <folder>'.
        function Host(mission, alone)
          local data, said, hosted = {}, {}, {}
          local view = setmetatable({ HostNow = function(self, m) table.insert(hosted, m.folder) end }, {
            __index = data,
            __newindex = function(t, key, value)
              if key == 'statusText' then table.insert(said, value) end
              data[key] = value
            end })
          local after = alone and function(m) table.insert(hosted, 'alone ' .. m.folder) end or nil
          FetchMap(view, mission, after)
          return table.concat(said, ' / ') .. ' | hosted ' .. table.concat(hosted, ',') .. ' | downloading ' ..
            tostring(view.mapFetch ~= nil)
        end)");
      Run(source);
    }
  };

  TEST_F(
    LuaCoopHost,
    AMissingMapComesFromTheMissionsOwnDownloadThenTheMissionIsHosted
  )
  {
    Run("zips['https://content/a.zip'] = true");
    EXPECT_EQ(
      Str("return Host({ name = 'Landing', folder = 'coop_a.v0003', mapUrl = 'https://content/a.zip' })"),
      "Downloading the map of Landing... / Downloading the map of Landing... 50 % | hosted coop_a.v0003 | "
      "downloading false"
    );
    EXPECT_EQ(Num("return table.getn(asked)"), 0.0); // the vault isn't asked
  }

  TEST_F(
    LuaCoopHost,
    AMissionWithoutADownloadAsksTheMapVaultByFolderName
  )
  {
    Run(
      "vault['folderName==\"coop_b.v0002\"'] = { attributes = { downloadUrl = 'https://content/b.zip' } } "
      "zips['https://content/b.zip'] = true"
    );
    EXPECT_EQ(
      Str("return Host({ name = 'Vault', folder = 'coop_b.v0002' })"),
      "Downloading the map of Vault... / Downloading the map of Vault... 50 % | hosted coop_b.v0002 | downloading false"
    );
    EXPECT_EQ(Str("return asked[1]"), "/data/mapVersion folderName==\"coop_b.v0002\"");
  }

  TEST_F(
    LuaCoopHost,
    AMapWithNoDownloadAnywhereIsNotHostedAndSaysWhy
  )
  {
    EXPECT_EQ(
      Str("return Host({ name = 'Lost', folder = 'coop_c.v0001', mapUrl = '' })"),
      "Downloading the map of Lost... / Can't host Lost: FAF has no download of the map coop_c.v0001. | hosted  | "
      "downloading false"
    );
  }

  TEST_F(
    LuaCoopHost,
    AFailedDownloadIsNotHostedAndSaysWhy
  )
  {
    EXPECT_EQ(
      Str("return Host({ name = 'Gone', folder = 'coop_d.v0001', mapUrl = 'https://content/gone.zip' })"),
      "Downloading the map of Gone... / Downloading the map of Gone... 50 % / Can't host Gone: the map coop_d.v0001 "
      "didn't download: HTTP 404. | hosted  | downloading false"
    );
  }

  TEST_F(
    LuaCoopHost,
    AGameStartedDuringTheDownloadIsNotHostedOver
  )
  {
    Run("zips['https://content/a.zip'] = true status.match = 'running'");
    EXPECT_EQ(
      Str("return Host({ name = 'Landing', folder = 'coop_a.v0003', mapUrl = 'https://content/a.zip' })"),
      "Downloading the map of Landing... / Downloading the map of Landing... 50 % / The map of Landing is installed; "
      "not hosted, as a game started meanwhile. | hosted  | downloading false"
    );
  }

  TEST_F(
    LuaCoopHost,
    AMissionPlayedAloneStartsOnceItsMapIsInstalledAndNotOverAGameStartedMeanwhile
  )
  {
    Run("zips['https://content/a.zip'] = true");
    EXPECT_EQ(
      Str("return Host({ name = 'Landing', folder = 'coop_a.v0003', mapUrl = 'https://content/a.zip' }, true)"),
      "Downloading the map of Landing... / Downloading the map of Landing... 50 % | hosted alone coop_a.v0003 | "
      "downloading false"
    );
    Run("status.match = 'running'");
    EXPECT_EQ(
      Str("return Host({ name = 'Other', folder = 'coop_e.v0001', mapUrl = 'https://content/a.zip' }, true)"),
      "Downloading the map of Other... / Downloading the map of Other... 50 % / The map of Other is installed; "
      "not started, as a game started meanwhile. | hosted  | downloading false"
    );
  }

  TEST_F(
    LuaCoopHost,
    ABuildThatCantDownloadMapsSaysSo
  )
  {
    Run("FafLibrary_InstallMap = nil");
    EXPECT_EQ(
      Str("return Host({ name = 'Landing', folder = 'coop_a.v0003', mapUrl = 'https://content/a.zip' })"),
      "Can't host Landing: its map coop_a.v0003 isn't on this computer, and this build can't download maps. | hosted  "
      "| "
      "downloading false"
    );
  }
} // namespace
