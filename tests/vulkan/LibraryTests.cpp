// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the macOS client's one Vulkan library (platform::posix::VulkanLibrary), which the
// engine loads (VulkanLoader.cpp) and SDL loads again for the window it makes, wherever the client was started.
#include "scfa/gal/backends/vulkan/VulkanLoader.h"

#include <cstdlib>
#include <filesystem>
#include <string>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#include <gtest/gtest.h>

#include "platform/Window.h"
#include "platform/posix/SystemPosix.h"

namespace
{
  /**
   * @brief Runs a test in a working folder without a library, as when the client is started from anywhere but its own.
   *
   * The parameter is SDL's video driver: the one for macOS, which has rules of its own for the library and shows
   * nothing here (a background process, no window), and the one without windows, which needs no screen.
   */
  class VulkanLibrary : public ::testing::TestWithParam<const char*>
  {
  protected:
    void SetUp() override
    {
      mBefore = std::filesystem::current_path();
      std::filesystem::current_path("/var/empty"); // every Mac has it, and nobody can write there

      ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, GetParam(), SDL_HINT_OVERRIDE));
      ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_MAC_BACKGROUND_APP, "1", SDL_HINT_OVERRIDE));
      if (!platform::window::Init()) {
        ASSERT_STREQ(GetParam(), "cocoa") << SDL_GetError();
        GTEST_SKIP() << SDL_GetError(); // no one is signed in at this computer's screen
      }
    }

    void TearDown() override
    {
      platform::window::Shutdown();
      std::filesystem::current_path(mBefore);
    }

    /**
     * @brief Lets SDL load Vulkan as for a window, then the engine.
     *
     * @pre Nothing in the process has opened the library: SDL finds one that is open by its bare name too.
     */
    static void ExpectOneLibrary()
    {
      ASSERT_TRUE(SDL_Vulkan_LoadLibrary(nullptr)) << SDL_GetError();
      scfa::gal::vulkan::Functions& engine = scfa::gal::vulkan::Vk();
      ASSERT_TRUE(engine.LoadGlobal());
      EXPECT_EQ(
        reinterpret_cast<PFN_vkGetInstanceProcAddr>(SDL_Vulkan_GetVkGetInstanceProcAddr()), engine.vkGetInstanceProcAddr
      );
    }

    [[nodiscard]] static std::filesystem::path BesideTheExecutable()
    {
      return std::filesystem::path(platform::posix::ExecutablePath()).replace_filename("libMoltenVK.dylib");
    }

  private:
    std::filesystem::path mBefore;
  };
} // namespace

TEST_P(
  VulkanLibrary,
  TheWindowSystemAndTheEngineLoadTheSameOne
)
{
  ASSERT_TRUE(SDL_UnsetEnvironmentVariable(SDL_GetEnvironment(), SDL_HINT_VULKAN_LIBRARY));
  ASSERT_NO_FATAL_FAILURE(ExpectOneLibrary());
  const std::filesystem::path library = platform::posix::VulkanLibrary();
  // By its name alone, another working folder could give another one.
  ASSERT_TRUE(std::filesystem::exists(library)) << library;
  EXPECT_TRUE(std::filesystem::equivalent(library, BesideTheExecutable()));
}

TEST_P(
  VulkanLibrary,
  AnotherOneNamedForSdlAloneDoesNotPartThem
)
{
  ASSERT_TRUE(SDL_SetEnvironmentVariable(SDL_GetEnvironment(), SDL_HINT_VULKAN_LIBRARY, "another.dylib", true));
  ASSERT_NO_FATAL_FAILURE(ExpectOneLibrary());
}

TEST_P(
  VulkanLibrary,
  OneOfTheVariableOfMacosDoesNotPartThem
)
{
  if (std::getenv("DYLD_LIBRARY_PATH") == nullptr) {
    GTEST_SKIP() << "macOS reads it at the start of a process: the test vulkan_library_of_the_variable sets it";
  }
  ASSERT_TRUE(SDL_UnsetEnvironmentVariable(SDL_GetEnvironment(), SDL_HINT_VULKAN_LIBRARY));
  ASSERT_NO_FATAL_FAILURE(ExpectOneLibrary());
  // Else the variable would have led nowhere, and nothing been tested.
  EXPECT_FALSE(std::filesystem::equivalent(platform::posix::VulkanLibrary(), BesideTheExecutable()));
}

INSTANTIATE_TEST_SUITE_P(
  Drivers,
  VulkanLibrary,
  ::testing::Values("cocoa", "offscreen"),
  [](const ::testing::TestParamInfo<const char*>& driver) {
    return std::string(driver.param);
  }
);
