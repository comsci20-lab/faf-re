// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

namespace moho
{
  /**
   * Address bundle:
   *
   * Shared net I/O chunk size used by TCP recv/send staging loops.
   */
  inline constexpr std::size_t kNetIoBufferSize = 0x800;
  inline constexpr std::size_t kNetTcpIoChunkSize = kNetIoBufferSize;
} // namespace moho
