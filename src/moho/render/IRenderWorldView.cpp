// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/render/IRenderWorldView.h"

namespace moho
{
  /**
   * Initializes one world-view render interface base object.
   */
  IRenderWorldView::IRenderWorldView() = default;

  void IRenderWorldView::Func1() {}

  bool IRenderWorldView::Func2()
  {
    return false;
  }

  bool IRenderWorldView::IsMiniMap()
  {
    return false;
  }
} // namespace moho
