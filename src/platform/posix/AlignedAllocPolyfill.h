// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (the Android client): C11's aligned_alloc where bionic lacks it.
// DirectXTex allocates its scratch rows with it off Windows (scoped.h, and std::aligned_alloc in
// DirectXTexImage.cpp and DirectXTexUtil.cpp); bionic declares it from API level 28 only, above the
// Android builds' 26 (cmake/toolchains/ndk.cmake). cmake/ScfaPosixClient.cmake force-includes
// this header into DirectXTex there, ahead of every other header, so <cstdlib>'s std::aligned_alloc
// names this one. posix_memalign is in every API level, and free releases its memory as DirectXTex
// releases aligned_alloc's.

#include <stdlib.h>

static inline void* aligned_alloc(
  const size_t alignment,
  const size_t size
)
{
  void* memory = nullptr;
  // posix_memalign takes no alignment below a pointer's; the pointer's serves a smaller one as well.
  return posix_memalign(&memory, alignment < sizeof(void*) ? sizeof(void*) : alignment, size) == 0 ? memory : nullptr;
}
