// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include <fstream>
#include <iterator>
#include <string>

#include "LuaTestSupport.h"

namespace
{
  using LuaVisualPresetHook = scfa_lua_tests::LuaFixture;

  TEST_F(
    LuaVisualPresetHook,
    ChangingAnOptionAfterRevertUsesTheRestoredPreset
  )
  {
    std::ifstream in(std::string(SCFA_HOOK_LUA_DIR) + "/options/optionslogic.lua", std::ios::binary);
    ASSERT_TRUE(in.good());
    Run(R"(
      function GetPreference(key) return 1 end
      Prefs = {GetFromCurrentProfile = function() return {preset = 'enhanced'} end}
      local data = {video = {items = {}}}
      function GetOptionsData() return data end
      optionItemMap = {}
      function GetRenderFeatures()
        return {api = 'vulkan', rayTracing = true, device = {options = {}}, features = {
          {key = 'preset', after = '', default = 'enhanced', states = {}, visualPreset = true},
          {key = 'water', after = 'preset', default = '1', states = {},
           presets = {enhanced = '1', original = '0'}}
        }}
      end
      function SetValue(key, value) pending[key] = value end
    )");
    Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    Run(R"(
      GetOptionsData()
      pending = {preset = 'enhanced', water = 1}
      optionItemMap.water.update(nil, 0, pending)
    )");
    EXPECT_EQ(Str("return pending.preset"), "custom");
    Run(R"(
      -- Launcher Revert replaces the pending values while keeping the controls.
      pending = {preset = 'enhanced', water = 1}
      optionItemMap.water.update(nil, 0, pending)
    )");
    EXPECT_EQ(Str("return pending.preset"), "custom");
    Run(R"(
      -- The stock dialog opens again with a fresh combo after Cancel.
      pending = {preset = 'enhanced', water = 1}
      optionItemMap.preset.control = {keyMap = {'original', 'enhanced'}, GetItem = function() return 2 end}
      optionItemMap.water.update(nil, 0)
    )");
    EXPECT_EQ(Str("return pending.preset"), "custom");
  }
} // namespace
