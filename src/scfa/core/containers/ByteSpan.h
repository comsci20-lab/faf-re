// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

namespace scfa
{
  struct ByteSpan
  {
    const char* begin{};
    const char* end{};

    [[nodiscard]]
    size_t size() const
    {
      return static_cast<size_t>(end - begin);
    }
  };
} // namespace scfa
