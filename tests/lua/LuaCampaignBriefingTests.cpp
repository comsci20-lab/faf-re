// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// The campaign's briefing on FAF's game data (data/scfa/lua/ui/campaign/operationbriefing.lua): its Launch button
// works, its title is the operation's name, and the 2007 calls of it open it too.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  // FAF's operationbriefing.lua, cut to what the hook goes around: CreateUI reads the operation's data, makes the title
  // from its opName and the Launch button, and leaves that disabled.
  constexpr const char* kPrelude = R"(
    prefs = {}
    Prefs = { SetToCurrentProfile = function(key, value) prefs[key] = value end }
    UIUtil = {
      CreateText = function(parent, text) title = text end,
      CreateButtonStd = function(parent, filename, label)
        return { label = label, Enable = function(self) self.enabled = true end }
      end,
    }
    operations = {
      ['/maps/x1ca_001/x1ca_001_operation.lua'] = { operationData = { long_name = 'Black Day' } },
      ['/maps/faf_coop/faf_coop_operation.lua'] = { operationData = { opName = 'Fort Clarke', long_name = 'Other' } },
    }
    function import(path) return operations[path] end
    function CreateUI(parent, scenarioPath)
      created = { parent = parent, scenarioPath = scenarioPath }
      local operationData = import(string.gsub(scenarioPath, '_scenario.lua', '_operation.lua')).operationData
      UIUtil.CreateText(parent, operationData.opName)
      launch = UIUtil.CreateButtonStd(parent, 'medium-uef', '<LOC opbrief_0003>Launch')
      other = UIUtil.CreateButtonStd(parent, 'medium-uef', 'Back')
    end
  )";

  class LuaCampaignBriefing : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      LuaFixture::SetUp();
      Run(kPrelude);
      const std::string path = std::string(SCFA_HOOK_LUA_DIR) + "/ui/campaign/operationbriefing.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    }
  };

  TEST_F(
    LuaCampaignBriefing,
    TheTitleIsTheOperationsName
  )
  {
    Run("CreateUI(nil, '/maps/x1ca_001/x1ca_001_scenario.lua')");
    EXPECT_EQ(Str("return title"), "Black Day");
    // A mission of FAF's names itself as FAF's briefing reads it.
    Run("CreateUI({}, '/maps/faf_coop/faf_coop_scenario.lua')");
    EXPECT_EQ(Str("return title"), "Fort Clarke");
  }

  TEST_F(
    LuaCampaignBriefing,
    OnlyLaunchIsEnabledAgain
  )
  {
    Run(
      "local create = UIUtil.CreateButtonStd CreateUI(nil, '/maps/x1ca_001/x1ca_001_scenario.lua')"
      " restored = UIUtil.CreateButtonStd == create"
    );
    EXPECT_EQ(Str("return tostring(launch.enabled)"), "true");
    EXPECT_EQ(Str("return tostring(other.enabled)"), "nil");
    EXPECT_EQ(Str("return tostring(restored)"), "true");
  }

  TEST_F(
    LuaCampaignBriefing,
    TheCallOf2007OpensTheOperationsMap
  )
  {
    Run("CreateUI('X1CA_001', { opMap = '/maps/x1ca_001/x1ca_001_scenario.lua' }, 'cybran')");
    EXPECT_EQ(Str("return tostring(created.parent)"), "nil");
    EXPECT_EQ(Str("return created.scenarioPath"), "/maps/x1ca_001/x1ca_001_scenario.lua");
    EXPECT_EQ(Str("return prefs.last_faction"), "cybran");
    EXPECT_EQ(Str("return title"), "Black Day");
  }
} // namespace
