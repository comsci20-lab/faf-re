// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/path/IPathTraveler.h"

namespace moho
{
  /**
   * Unlinks the queue node from whatever path-queue list it is currently threaded into before the derived object's
   * storage is released.
   */
  IPathTraveler::~IPathTraveler() = default;

  /**
   * Base no-op hook for accepted path payload callbacks.
   */
  void IPathTraveler::OnPathAccepted(
    const SNavPath&
  )
  {}

  /**
   * Base no-op hook for search-cancel callbacks.
   */
  void IPathTraveler::OnPathSearchCancelled() {}

  /**
   * Base no-op hook for rejected path payload callbacks.
   */
  void IPathTraveler::OnPathRejected(
    const SNavPath&
  )
  {}

  bool IPathTraveler::GetFlowFieldKey(
    SFlowFieldKey&
  ) const
  {
    return false;
  }

  bool IPathTraveler::CanTraverseCellStatic(
    const SOCellPos& cellPos
  ) const
  {
    return CanTraverseCell(cellPos);
  }

  bool IPathTraveler::ShouldSearchGoalRect(
    const scfa::Rect2i& rect
  ) const
  {
    return ShouldSearchRect(rect);
  }
} // namespace moho
