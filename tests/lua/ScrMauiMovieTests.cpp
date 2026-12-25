// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The UI's film control (src/moho/ui/CMauiMovie.cpp) while no film is open in it: the file is missing, or the game runs
// with /nomovie. FAF's /lua/ui/campaign/operationbriefing.lua asks such a control for its length in every frame of its
// progress bar, which crashed the game.

#include <gtest/gtest.h>

#include "LuaTestSupport.h"
#include "moho/ui/UiRuntimeTypes.h"

namespace
{
  class ScrMauiMovie : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      // What the control's constructor takes from /lua/lazyvar.lua.
      Run("import = function(path) return { Create = function(value) return { value } end } end");
      Run("movie = {}");
      lua_pushcclosure(L(), &moho::cfunc_CMauiMovieGetNumFrames, 0);
      lua_setglobal(L(), "GetNumFrames");
      lua_pushcclosure(L(), &moho::cfunc_CMauiMovieGetFrameRate, 0);
      lua_setglobal(L(), "GetFrameRate");
    }
  };

  TEST_F(
    ScrMauiMovie,
    WithoutAFilmItsLengthIsZero
  )
  {
    LuaPlus::LuaObject table = Run("return movie");
    const moho::CMauiMovie movie(&table, nullptr);
    ASSERT_EQ(movie.mMovie, nullptr);
    // As Movie:GetLength of /lua/maui/movie.lua works it out.
    EXPECT_EQ(Num("return GetNumFrames(movie) / GetFrameRate(movie)"), 0.0);
  }

  TEST_F(
    ScrMauiMovie,
    RestoringTheWindowWithoutAFilmPlaysNothing
  )
  {
    LuaPlus::LuaObject table = Run("return movie");
    moho::CMauiMovie movie(&table, nullptr);
    movie.mIsMinimized =
      true; // its film was playing as the window went, and a script has set one since that isn't there
    movie.OnMinimized(false);
    EXPECT_FALSE(movie.mIsMinimized);
  }
} // namespace
