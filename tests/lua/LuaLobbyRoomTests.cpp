// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// scfa-re's lobby screen (data/scfa/modules/lua/ui/room/roomview.lua) without a lobby: which seats Fill with AI fills.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLobbyRoom : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/../room/roomview.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      Run(
        R"(
        function LOG() end
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then
            return { Colors = {}, Scale = function(n) return n end }
          end
          return {}
        end
        function Seats(info, count)
          if info.firstUpdateAvailableSlotsDone == nil then
            info.firstUpdateAvailableSlotsDone = true
          end
          local seats = OpenSeats(info, count)
          for i, slot in seats do
            seats[i] = tostring(slot)
          end
          return table.concat(seats, ',')
        end)"
      );
      Run(source);
    }
  };

  TEST_F(
    LuaLobbyRoom,
    FillWithAiTakesEmptySeatsAndLeavesPlayersAndClosedSeats
  )
  {
    EXPECT_EQ(
      Str(
        "return Seats({ PlayerOptions = { [1] = { Human = true }, [3] = { Human = false } }, ClosedSlots = { [4] = "
        "true } }, "
        "6)"
      ),
      "2,5,6"
    );
  }

  TEST_F(
    LuaLobbyRoom,
    AFullOrAllClosedLobbyHasNoSeatToFill
  )
  {
    EXPECT_EQ(Str("return Seats({ PlayerOptions = { { Human = true }, { Human = true } }, ClosedSlots = {} }, 2)"), "");
    EXPECT_EQ(Str("return Seats({ PlayerOptions = {}, ClosedSlots = { true, true } }, 2)"), "");
  }

  TEST_F(
    LuaLobbyRoom,
    AnEmptyLobbyFillsEverySeatUpToItsSlotCount
  )
  {
    EXPECT_EQ(Str("return Seats({ PlayerOptions = {}, ClosedSlots = {} }, 3)"), "1,2,3");
  }

  TEST_F(
    LuaLobbyRoom,
    NoSeatIsOpenBeforeTheMapHasSetTheSeatCount
  )
  {
    EXPECT_EQ(
      Str("return Seats({ PlayerOptions = {}, ClosedSlots = {}, firstUpdateAvailableSlotsDone = false }, 16)"), ""
    );
  }
} // namespace
