// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

namespace gpg::core
{
  template <class T>
  struct IntrusiveLink
  {
    // Layout here is intentionally opaque; game uses doubly-linked ring.
    T prev{nullptr};
    T next{nullptr};
  };
} // namespace gpg::core
