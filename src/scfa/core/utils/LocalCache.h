// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>

namespace scfa
{
  /**
   * Added in our engine implementation: the directory the engine keeps its caches in (compiled shaders, translated
   * effects, compiled scripts): SCFA_SHADER_CACHE_DIR, else %LOCALAPPDATA%\FAForever\ShaderCache.
   */
  [[nodiscard]] const std::string& LocalCacheDirectory();

  /**
   * Added in our engine implementation: this executable's size and last write time, hashed, so a rebuild gets cache
   * entries of its own.
   */
  [[nodiscard]] std::uint64_t ExecutableIdentity();
} // namespace scfa
