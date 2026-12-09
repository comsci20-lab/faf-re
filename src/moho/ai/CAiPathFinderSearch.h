// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

/**
 * The tests `PathQueue` asks a `CAiPathFinder` about on every edge it looks at: in bounds, distance estimate, goal
 * cell, rect worth searching. The virtual overrides in CAiPathFinder.cpp are these functions; defining them here lets
 * the path queue call them directly and the compiler inline them (engine addition, same answers as the binary's
 * functions whose addresses each one names).
 *
 * Included by CAiPathFinder.cpp and the path queue only: it needs the sim's map for the playable rect.
 */

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

#include "moho/ai/CAiPathFinder.h"
#include "moho/sim/Sim.h"
#include "moho/sim/STIMap.h"

namespace moho
{
  inline bool CAiPathFinder::IsStrictRect(
    const gpg::Rect2i& rect
  )
  {
    return rect.x0 < rect.x1 && rect.z0 < rect.z1;
  }

  inline bool CAiPathFinder::CellInRectInclusiveExclusive(
    const SOCellPos& cellPos,
    const gpg::Rect2i& rect
  )
  {
    const int x = static_cast<int>(cellPos.x);
    const int z = static_cast<int>(cellPos.z);
    return rect.x0 <= x && x < rect.x1 && rect.z0 <= z && z < rect.z1;
  }

  inline bool CAiPathFinder::RectsOverlapStrict(
    const gpg::Rect2i& lhs,
    const gpg::Rect2i& rhs
  )
  {
    return lhs.x0 < rhs.x1 && rhs.x0 < lhs.x1 && lhs.z0 < rhs.z1 && rhs.z0 < lhs.z1;
  }

  inline bool CAiPathFinder::RectInsideRect(
    const gpg::Rect2i& inner,
    const gpg::Rect2i& outer
  )
  {
    return outer.x0 <= inner.x0 && inner.x1 <= outer.x1 && outer.z0 <= inner.z0 && inner.z1 <= outer.z1;
  }

  inline gpg::Rect2i CAiPathFinder::GoalOuterRect(
    const SAiNavigatorGoal& goal
  )
  {
    return {goal.minX, goal.minZ, goal.maxX, goal.maxZ};
  }

  inline gpg::Rect2i CAiPathFinder::GoalInnerRect(
    const SAiNavigatorGoal& goal
  )
  {
    return {goal.aux0, goal.aux1, goal.aux2, goal.aux3};
  }

  /**
   * Inlined block from FUN_005AA860: test the recent search rectangles.
   *
   * 0x005AA886..0x005AA8A5 skip an entry only when one rect lies wholly past
   * the other's far edge (`history.x1 < rect.x0`, ...), so rects that merely
   * share an edge still count. Both rects must then be non-empty
   * (0x005AA8A7..0x005AA8B6, `FUN_00416F40` = `Rect2i::IsEmpty` on the entry).
   */
  inline bool CAiPathFinder::RectHistoryIntersects(
    const gpg::Rect2i& rect
  ) const
  {
    for (const gpg::Rect2i& historyRect : mRecentSearchRects) {
      const bool touches = rect.x0 <= historyRect.x1 && historyRect.x0 <= rect.x1 && rect.z0 <= historyRect.z1 &&
        historyRect.z0 <= rect.z1;
      if (touches && IsStrictRect(rect) && IsStrictRect(historyRect)) {
        return true;
      }
    }
    return false;
  }

  /**
   * Address: 0x005AA680 (FUN_005AA680, `IsInBounds`)
   *
   * What it does:
   * Admits an edge purely on where it lands: neither the source cell nor the
   * running cost is consulted, so the path queue may ask before it works the
   * cost out.
   */
  inline bool CAiPathFinder::SearchInBounds(
    const SOCellPos& toCell
  ) const
  {
    return SearchBounds().Admits(toCell);
  }

  inline CAiPathFinder::SSearchBounds CAiPathFinder::SearchBounds() const
  {
    SSearchBounds out{};
    out.admitsAll = mUseWholeMap != 0u || mInsidePlayableRect == 0u;
    if (out.admitsAll) {
      return out;
    }
    const gpg::Rect2i& bounds = mSim->mMapData->mPlayableRect;
    out.margin = static_cast<float>(static_cast<std::int32_t>(mMaxFootprintSpan));
    out.x0 = static_cast<float>(bounds.x0);
    out.z0 = static_cast<float>(bounds.z0);
    out.x1 = static_cast<float>(bounds.x1);
    out.z1 = static_cast<float>(bounds.z1);
    return out;
  }

  inline bool CAiPathFinder::SSearchBounds::Admits(
    const SOCellPos& toCell
  ) const
  {
    if (admitsAll) {
      return true;
    }

    // Coordinates are widened through their unsigned 16-bit representation, so a
    // cell that has wrapped past 0x7FFF reads as a large positive and fails the
    // upper-bound test rather than passing the lower one.
    const float x = static_cast<float>(static_cast<std::uint16_t>(toCell.x));
    const float z = static_cast<float>(static_cast<std::uint16_t>(toCell.z));
    if (x0 > (x - margin)) {
      return false;
    }
    return z0 <= (z - margin) && (x + margin) <= x1 && (z + margin) <= z1;
  }

  /**
   * Address: 0x005AA590 (FUN_005AA590, `GetHeuristicCost`)
   */
  inline float CAiPathFinder::SearchHeuristic(
    const SOCellPos& cellPos
  ) const
  {
    const gpg::Rect2i outer = GoalOuterRect(mGoal);

    int dx = std::max(0, outer.x0 - static_cast<int>(cellPos.x));
    dx = std::max(dx, static_cast<int>(cellPos.x) - outer.x1 + 1);

    int dz = std::max(0, outer.z0 - static_cast<int>(cellPos.z));
    dz = std::max(dz, static_cast<int>(cellPos.z) - outer.z1 + 1);

    const float adx = std::fabs(static_cast<float>(dx));
    const float adz = std::fabs(static_cast<float>(dz));
    return ComputeOctileDistanceCore(adx, adz) * 1.01f;
  }

  /**
   * Address: 0x005AA960 (FUN_005AA960, `IsGoalCandidateCell`)
   */
  inline bool CAiPathFinder::SearchIsGoalCell(
    const SOCellPos& cellPos
  ) const
  {
    const gpg::Rect2i outer = GoalOuterRect(mGoal);
    if (!CellInRectInclusiveExclusive(cellPos, outer)) {
      return false;
    }

    const gpg::Rect2i inner = GoalInnerRect(mGoal);
    if (static_cast<int>(cellPos.x) < inner.x0 || inner.x1 <= static_cast<int>(cellPos.x)) {
      return true;
    }
    return static_cast<int>(cellPos.z) < inner.z0 || inner.z1 <= static_cast<int>(cellPos.z);
  }

  /**
   * Address: 0x005AA860 (FUN_005AA860, `ShouldSearchRect`)
   */
  inline bool CAiPathFinder::SearchWantsRect(
    const gpg::Rect2i& rect
  ) const
  {
    if (!IsStrictRect(rect)) {
      return false;
    }

    // Both of the first two tests fall THROUGH to the goal test when they fail -
    // neither one is the whole answer. 0x005AA860 threads them that way: the
    // `mSearchType == 0` / probe arm at 0x005AA8D5 jumps to the goal arm at
    // 0x005AA8F0 on each of its four misses (0x005AA8DF, 0x005AA8E4, 0x005AA8E9)
    // and only returns true at 0x005AA8EE, and the history walk likewise drops
    // into 0x005AA8F0 once it runs off the end of the ring (0x005AA8C7).
    //
    // Returning the anchor test's result directly - which is what this did -
    // meant that on an idle-type search, which is what every *initial* path
    // request is (`BeginThinking` sets `mPathRequestMode = 0`, confirmed at
    // 0x005ADBAB), level-0 refinement was permitted only on the unit's own cell
    // and never anywhere near the goal. The search then had no way to finish: it
    // flooded the cluster graph and ran the open set dry short of the goal
    // (measured: 81 level-0 expansions against 11610 cluster edges, failing 8.9
    // cells out). The unit followed the partial path into whatever stood in the
    // way and wedged there.
    if (mSearchType == AIPATHSEARCH_None || mUseGoalBoundaryProbe != 0u) {
      // 0x005AA8D5 reads the anchor with `movzx`: the uint16 lanes widen
      // unsigned, so they are compared as they are rather than through the
      // signed SOCellPos (which made 0x8000..0xFFFF negative).
      const int anchorX = static_cast<int>(mAnchorCell.x);
      const int anchorZ = static_cast<int>(mAnchorCell.z);
      if (rect.x0 <= anchorX && anchorX < rect.x1 && rect.z0 <= anchorZ && anchorZ < rect.z1) {
        return true;
      }
    } else if (RectHistoryIntersects(rect)) {
      return true;
    }

    const gpg::Rect2i goalOuter = GoalOuterRect(mGoal);
    if (!RectsOverlapStrict(rect, goalOuter)) {
      return false;
    }

    // 0x005AA917 / 0x005AA91B: a degenerate goal rectangle answers false rather
    // than falling into the inner-rect comparison.
    if (!IsStrictRect(goalOuter)) {
      return false;
    }

    const gpg::Rect2i goalInner = GoalInnerRect(mGoal);
    return !RectInsideRect(rect, goalInner);
  }
} // namespace moho
