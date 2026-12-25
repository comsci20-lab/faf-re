// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/RenderGeometryBuffers.h"

namespace moho
{
  void RenderGeometryBuffers::Reset() noexcept
  {
    mIndexBuffer.reset();
    mVertexBuffer.reset();
    mVertexFormat.reset();
  }
} // namespace moho
