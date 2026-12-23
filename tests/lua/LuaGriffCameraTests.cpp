// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// The camera under the fingers of the touch scheme Griff (data/scfa/modules/lua/ui/griff/griff.lua): two fingers move
// and zoom it, but not while the game holds the view's input, as in a mission's cutscene. FAF's controls are stand-ins
// that take whatever is asked of them; the camera looks straight down, a pixel of the picture to a unit at a zoom of
// 100.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaGriffCamera : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        local StandIn = {}
        function New() return setmetatable({}, StandIn) end
        StandIn.__index = New
        StandIn.__call = New

        camera = {focus = {0, 0, 0}, zoom = 100, moves = 0}
        function camera:SaveSettings() return {Focus = self.focus, Zoom = self.zoom} end
        function camera:RestoreSettings(settings)
          self.focus, self.zoom, self.moves = settings.Focus, settings.Zoom, self.moves + 1
        end
        function camera:GetMinZoom() return 10 end
        function camera:GetMaxZoom() return 1000 end
        function GetCamera() return camera end
        view = {locked = false}
        function view:IsInputLocked() return self.locked end
        function Vector(x, y, z) return {x, y, z} end
        function UnProject(_, place)
          local scale = camera.zoom / 100
          return {camera.focus[1] + place[1] * scale, 0, camera.focus[3] + place[2] * scale}
        end

        -- The controls Griff makes: what it does in a frame is their OnFrame.
        controls = {}
        files = {
          ['/lua/maui/group.lua'] = {
            Group = function()
              table.insert(controls, New())
              return controls[table.getn(controls)]
            end,
          },
          ['/lua/ui/game/worldview.lua'] = {viewLeft = view},
          ['/lua/ui/game/gamemain.lua'] = {gameUIHidden = true},
        }
        function import(name) return files[name] or New() end
        -- Of what Griff warns, the camera's matters here: the rest comes from what the stand-ins lack.
        function WARN(text)
          if string.find(text, 'camera') then
            warned = text
          end
        end
        for _, name in {'Box', 'Frame', 'Escapes', 'Ended', 'Opened', 'Groups', 'Selection'} do
          _G['Griff_' .. name] = function() end
        end
        function Griff_Wanted() return true end
        function Griff_DraftPlans() return -1 end)");
      const std::string path = std::string(SCFA_GRIFF_LUA_DIR) + "/griff.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      Run(std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()));
      Run(R"(
        Start(New())
        function Frame()
          for _, control in controls do
            local OnFrame = rawget(control, 'OnFrame')
            if OnFrame then
              OnFrame(control, 0.1)
            end
          end
        end
        Frame())");
    }
  };

  TEST_F(
    LuaGriffCamera,
    TwoFingersMoveAndZoomTheCamera
  )
  {
    Run("PinchStart(50, 0, 100, 1) Pinch(60, 0, 100)");
    EXPECT_TRUE(Bool("return camera.focus[1] == -10")) << "what was under the fingers is under them again";
    EXPECT_TRUE(Bool("return camera.zoom == 100"));
    Run("Frame() Pinch(60, 0, 200)");
    EXPECT_TRUE(Bool("return camera.zoom == 50")) << "twice as far apart: twice as near";
  }

  TEST_F(
    LuaGriffCamera,
    NoFingerTakesTheCameraOfACutscene
  )
  {
    Run("view.locked = true Frame() PinchStart(50, 0, 100, 1) Pinch(60, 0, 200)");
    EXPECT_TRUE(Bool("return camera.moves == 0"));
    // Fingers that were down before it, and stay down after it.
    Run("view.locked = false Frame() PinchStart(50, 0, 100, 1) view.locked = true Pinch(60, 0, 200)");
    Run("view.locked = false Frame() Pinch(70, 0, 300)");
    EXPECT_TRUE(Bool("return camera.moves == 0"));
    EXPECT_TRUE(Bool("return warned == nil")) << Str("return tostring(warned)");
  }

  // Griff Enhanced: two fingers' second tap brings the selection back and runs FAF's zoom-pop at the fingers' place.
  TEST_F(
    LuaGriffCamera,
    TwoFingersSecondTapPopsAtTheirPlaceWithTheSelectionBack
  )
  {
    Run(R"(
      selected = {'tank'}
      function GetSelectedUnits() return selected end
      function SelectUnits(units) selected = units end
      -- FAF's module, whose functions take what it lacks from the globals.
      popper = setmetatable({}, {__index = _G})
      function popper.ToggleZoomPop() popped = (popped or 0) + 1 at = popper.GetMouseWorldPos() end
      files['/lua/ui/game/zoompopper.lua'] = popper
      function GetMouseWorldPos() return 'the mouse' end)");
    Run("Deselect()");
    EXPECT_TRUE(Bool("return selected == nil"));
    Run("ZoomPop(50, 20, 1)");
    EXPECT_TRUE(Bool("return selected[1] == 'tank'"));
    EXPECT_TRUE(Bool("return popped == 1 and at[1] == 50 and at[3] == 20"));
    EXPECT_TRUE(Bool("return popper.GetMouseWorldPos() == 'the mouse'")) << "the key goes on popping at the mouse";
    // An order let go in place of the selection, which is there still: nothing older comes back over it.
    Run("Deselect() selected = {'boat'} EndCommandMode() ZoomPop(0, 0, 1)");
    EXPECT_TRUE(Bool("return selected[1] == 'boat' and popped == 2"));
    // Units selected with nothing let go before: the next double tap brings nothing older.
    Run("selected = nil Deselect() ZoomPop(0, 0, 1)");
    EXPECT_TRUE(Bool("return selected == nil and popped == 3"));
    // An error of FAF's leaves the key its mouse.
    Run("function popper.ToggleZoomPop() error('no camera') end ZoomPop(0, 0, 1)");
    EXPECT_TRUE(Bool("return popper.GetMouseWorldPos() == 'the mouse'"));
    // A cutscene's camera is the game's.
    Run("function popper.ToggleZoomPop() popped = popped + 1 end view.locked = true ZoomPop(0, 0, 1)");
    EXPECT_TRUE(Bool("return popped == 3"));
  }

  // The jump to the selection, the group's double tap, leaves a cutscene's camera alone too.
  TEST_F(
    LuaGriffCamera,
    TheJumpToTheGroupWaitsForTheCutscene
  )
  {
    Run(R"(
      local unit = {}
      function unit:GetPosition() return {30, 0, 40} end
      function GetSelectedUnits() return {unit} end
      function EntityCategoryFilterDown(_, units) return units end
      categories = {})");
    Run("view.locked = true ToGroup(0)");
    EXPECT_TRUE(Bool("return camera.moves == 0"));
    Run("view.locked = false ToGroup(0)");
    EXPECT_TRUE(Bool("return camera.moves == 1 and camera.focus[1] == 30 and camera.focus[3] == 40"));
  }
} // namespace
