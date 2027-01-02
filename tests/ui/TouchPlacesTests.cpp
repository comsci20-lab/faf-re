// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #1113): Lua lays the interface out in units that start beside a phone's
// camera hole, and the touch layer counts the picture's pixels. The places the two tell each other must name the same
// spot on the screen.

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "lua/LuaObject.h"
#include "lua/LuaPrimitives.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/ui/GriffInput.h"
#include "moho/ui/GriffShown.h"
#include "moho/ui/TouchMenus.h"
#include "moho/ui/UiPlacement.h"

namespace
{
  namespace shown = moho::griff::shown;

  /**
   * Two pixels a unit, and a camera hole that takes 100 pixels at the left and 40 at the top.
   */
  class TouchPlaces : public testing::Test
  {
  protected:
    void SetUp() override
    {
      moho::UI_SetPixelsPerUnit(2.0f);
      moho::UI_SetSafeInsets({100, 40, 0, 0});
    }

    void TearDown() override
    {
      for (int piece = 0; piece < shown::kPieces; ++piece) {
        shown::Set(static_cast<shown::Piece>(piece), {});
      }
      Run("Touch_SetMenuBoxes", "Touch_SetMenuBoxes()");
      moho::UI_SetSafeInsets({});
      moho::UI_SetPixelsPerUnit(std::nullopt);
    }

    /**
     * Runs the text with this engine function in reach.
     */
    void Run(
      const std::string_view function,
      const std::string& source
    )
    {
      for (auto* form = moho::SCR_UserLuaInitSet().mForms; form != nullptr; form = form->mNextInSet) {
        if (form->mName != nullptr && std::string_view(form->mName) == function) {
          form->Run(&mState);
        }
      }
      lua_State* const lua = mState.GetCState();
      ASSERT_EQ(luaL_loadbuffer(lua, source.c_str(), source.size(), "=test"), 0);
      ASSERT_EQ(LuaCallProtected(lua, 0, 1), 0) << lua_tostring(lua, -1);
    }

    /**
     * A piece's numbers as Lua reads them.
     */
    std::vector<float> Shown(
      const shown::Piece piece
    )
    {
      Run(
        "Griff_Shown",
        "values = {} count = Griff_Shown(" + std::to_string(static_cast<int>(piece)) + ", values) return values"
      );
      std::vector<float> values;
      lua_State* const lua = mState.GetCState();
      for (int at = 1;; ++at) {
        lua_rawgeti(lua, -1, at);
        if (lua_isnumber(lua, -1) == 0) {
          return values;
        }
        values.push_back(static_cast<float>(lua_tonumber(lua, -1)));
        lua_pop(lua, 1);
      }
    }

    LuaPlus::LuaState mState{LuaPlus::LuaState::LIB_BASE};
  };

  TEST_F(
    TouchPlaces,
    LuaDrawsWhatAFingerDoesUnderTheFinger
  )
  {
    shown::Set(shown::kHandle, {300, 240, 500, 440, 12, 1, 0});
    EXPECT_EQ(Shown(shown::kHandle), (std::vector<float>{100, 100, 200, 200, 12, 1, 0})) << "the count is no place";
    shown::Set(shown::kRing, {300, 240});
    EXPECT_EQ(Shown(shown::kRing), (std::vector<float>{100, 100}));
    shown::Set(shown::kBox, {100, 40, 300, 240});
    EXPECT_EQ(Shown(shown::kBox), (std::vector<float>{0, 0, 100, 100}));
    shown::Set(shown::kRest, {3, 7});
    EXPECT_EQ(Shown(shown::kRest), (std::vector<float>{3, 7})) << "what a rest found has no place";
  }

  TEST_F(
    TouchPlaces,
    AStrokeKeepsItsKindAndItsCount
  )
  {
    shown::Set(shown::kStroke, {1, 9, 300, 240, 2, 100, 40, 500, 440});
    EXPECT_EQ(Shown(shown::kStroke), (std::vector<float>{1, 9, 100, 100, 2, 0, 0, 200, 200}));
  }

  TEST_F(
    TouchPlaces,
    AButtonIsPressedWhereItIsDrawn
  )
  {
    Run("Griff_HudPlaces", "Griff_HudPlaces(0,0,100,100,1, 0,0,0,0,1, 0,0,0,0,1, 0,0,0,0,1, 0,0,0,0,1, 0,0,0,0,1)");
    const auto places = moho::griff::input::HudPlaces();
    EXPECT_EQ(
      (std::vector<float>(places.begin(), places.begin() + 10)),
      (std::vector<float>{100, 40, 300, 240, 1, 0, 0, 0, 0, 1})
    ) << "a button that is not there stays empty";
  }

  TEST_F(
    TouchPlaces,
    ADialogTakesTheFingersOverIt
  )
  {
    Run("Touch_SetMenuBoxes", "Touch_SetMenuBoxes(0, 0, 100, 100)");
    EXPECT_TRUE(moho::touch::menus::InMenuBox(290.0f, 230.0f));
    EXPECT_TRUE(moho::touch::menus::InMenuBox(101.0f, 41.0f));
    EXPECT_FALSE(moho::touch::menus::InMenuBox(90.0f, 50.0f));
    EXPECT_FALSE(moho::touch::menus::InMenuBox(310.0f, 50.0f));
  }
} // namespace
