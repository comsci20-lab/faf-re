// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstdint>

namespace moho
{
  extern float ren_SelectionSizeFudge;

  extern float ren_SelectionHeightFudge;

  extern float ren_UnitSelectionScale;

  extern std::uint32_t ren_SelectColor;

  extern float ren_SelectBracketMinPixelSize;

  extern float ren_SelectBracketSize;

  /**
   * Imports `/lua/renderselectparams.lua`, applies selection render tuning fields when present, and returns the
   * caller-owned sentinel pointer unchanged.
   */
  [[nodiscard]] void* LoadLuaSelectionParams(void* selectionParamsSentinel);

  /**
   * Cross-TU accessor for the one-shot "the Lua tuning table has already been imported" latch.
   * `func_DrawSelectionBrackets` both tests it and republishes it.
   */
  [[nodiscard]] void*& SelectionParamsSentinel() noexcept;
} // namespace moho
