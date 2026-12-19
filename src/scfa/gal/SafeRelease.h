// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

namespace scfa::gal
{
  /**
   * Releases a COM object the caller owns and clears the pointer. Both backends release their interfaces this way; most
   * sites inline it and the addresses above are the out-of-line copies the compiler kept.
   */
  template <class T>
  void SafeRelease(
    T*& object
  )
  {
    if (object != nullptr) {
      object->Release();
    }
    object = nullptr;
  }
} // namespace scfa::gal
