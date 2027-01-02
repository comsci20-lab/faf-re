// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

/**
 * Added in our engine implementation (issue #1113): the options Display mode and Resolution as one text, which the
 * start, the console command SC_PrimaryAdapter and the options' Lua (data/scfa/modules/lua/ui/screenmode.lua) share:
 *
 * - `windowed`
 * - `fullscreen`, or a resolution `width,height,rate`: Full screen at the display's own resolution, or at that one
 * - `borderless`, or `borderless,width,height,rate`: the same for Borderless window
 */
namespace moho
{
  inline constexpr std::string_view kWindowedMode{"windowed"};
  inline constexpr std::string_view kFullscreenMode{"fullscreen"};
  inline constexpr std::string_view kBorderlessMode{"borderless"};

  /**
   * @brief The Resolution option's key for the display's own.
   */
  inline constexpr std::string_view kDisplayResolution{"display"};

  struct ScreenMode
  {
    bool windowed = false;
    bool staysInSight = false;     // Borderless window: another program that takes the keyboard changes nothing
    std::string_view resolution{}; // "width,height,rate"; empty for the display's own, and in a window
  };

  namespace screen_mode
  {
    /**
     * @brief Whether `text` is `word` in letters of any size; `word` is in small ones.
     */
    [[nodiscard]] constexpr bool Is(
      const std::string_view text,
      const std::string_view word
    ) noexcept
    {
      if (text.size() != word.size()) {
        return false;
      }
      for (std::size_t index = 0; index < text.size(); ++index) {
        const char letter = text[index];
        if ((letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter) != word[index]) {
          return false;
        }
      }
      return true;
    }

    [[nodiscard]] constexpr bool IsResolution(
      const std::string_view text
    ) noexcept
    {
      return !text.empty() && text.front() >= '0' && text.front() <= '9';
    }
  } // namespace screen_mode

  /**
   * @brief What a text asks for. One that says nothing (empty, damaged, `overridden`) is what a new profile has:
   * Full screen at the display's own resolution.
   * @return Its resolution is a part of `text`.
   */
  [[nodiscard]] constexpr ScreenMode ReadScreenMode(
    const std::string_view text
  ) noexcept
  {
    if (screen_mode::Is(text, kWindowedMode)) {
      return {.windowed = true};
    }
    const bool staysInSight = screen_mode::Is(text.substr(0, kBorderlessMode.size()), kBorderlessMode);
    const std::string_view rest = staysInSight ? text.substr(kBorderlessMode.size()) : text;
    const std::string_view resolution = staysInSight && rest.starts_with(',') ? rest.substr(1) : rest;
    return {
      .staysInSight = staysInSight,
      .resolution = screen_mode::IsResolution(resolution) ? resolution : std::string_view{},
    };
  }

  /**
   * @brief What a profile holds: the two options, and `primary_adapter`, which FAF's game and older builds know alone.
   */
  struct SavedScreenMode
  {
    std::string_view primaryAdapter;
    std::string_view displayMode;
    std::string_view resolution;

    /**
     * @brief Whether the two options count. They don't where `primary_adapter` says something else: another build was
     * the last to change it.
     */
    [[nodiscard]] constexpr bool OptionsCount() const noexcept
    {
      const bool windowed = displayMode == kWindowedMode;
      const bool displays = resolution == kDisplayResolution;
      if (
        (!windowed && displayMode != kFullscreenMode && displayMode != kBorderlessMode) ||
        (!displays && !screen_mode::IsResolution(resolution))
      ) {
        return false;
      }
      return primaryAdapter.empty() ||
        primaryAdapter ==
        (windowed     ? kWindowedMode
           : displays ? kBorderlessMode
                      : resolution);
    }

    /**
     * @brief The text for ReadScreenMode.
     *
     * `1024,768,60` without the options is what FAF writes into each new profile, and nobody's choice: Full screen at
     * the display's own resolution.
     */
    [[nodiscard]] std::string Text() const
    {
      if (!OptionsCount()) {
        return std::string(primaryAdapter == "1024,768,60" ? kFullscreenMode : primaryAdapter);
      }
      if (displayMode == kWindowedMode || resolution == kDisplayResolution) {
        return std::string(displayMode);
      }
      return displayMode == kBorderlessMode ? std::string(kBorderlessMode) + "," + std::string(resolution)
                                            : std::string(resolution);
    }

    /**
     * @brief The resolution chosen for full screen, also while the game is in a window; empty for the display's own.
     */
    [[nodiscard]] constexpr std::string_view FullscreenResolution() const noexcept
    {
      if (OptionsCount()) {
        return resolution == kDisplayResolution ? std::string_view{} : resolution;
      }
      return primaryAdapter == "1024,768,60" ? std::string_view{} : ReadScreenMode(primaryAdapter).resolution;
    }
  };

  /**
   * @brief How many heads a start makes: a second one only for Full screen, with a second adapter kept (not `disabled`)
   * and a second display there. Without that display the kept adapter waits in the profile.
   */
  [[nodiscard]] constexpr int HeadsMadeAtStartup(
    const ScreenMode& mode,
    const bool secondAdapterKept,
    const bool secondDisplayThere
  ) noexcept
  {
    return !mode.windowed && !mode.staysInSight && secondAdapterKept && secondDisplayThere ? 2 : 1;
  }
} // namespace moho
