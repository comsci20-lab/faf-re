// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (see UiPlacement.h).

#include "moho/ui/UiPlacement.h"

#include <utility>

#include "moho/ui/UiRuntimeTypes.h"
#include "moho/ui/UiTransition.h"

namespace moho
{
  namespace
  {
    UiPlacement sHandling; // of the control that handles an event now
    UiPlacement sDragged;  // of the one whose drag runs

    [[nodiscard]] SMauiEventData InLayout(
      SMauiEventData event,
      const UiPlacement& placement
    ) noexcept
    {
      const math::Vector2f at = placement.ToLayout(event.mMousePos.x, event.mMousePos.y);
      event.mMousePos.x = at.x;
      event.mMousePos.y = at.y;
      return event;
    }
  } // namespace

  UiPlacement UI_PlacementOf(
    const CMauiControl* const control
  ) noexcept
  {
    UiPlacement placement;
    if (!UI_HasPlacements()) {
      return placement;
    }
    for (const CMauiControl* c = control; c != nullptr; c = c->mParent) {
      if (c->mTransitions != nullptr) {
        placement = placement.Under(c->mTransitions->mPlacement);
      }
    }
    return placement;
  }

  bool UI_HitsOnScreen(
    CMauiControl* const control,
    const float x,
    const float y
  )
  {
    if (!UI_HasPlacements()) {
      return control->HitTest(x, y);
    }
    const math::Vector2f at = UI_PlacementOf(control).ToLayout(x, y);
    return control->HitTest(at.x, at.y);
  }

  SMauiEventData UI_EventInLayout(
    const CMauiControl* const control,
    const SMauiEventData& event
  ) noexcept
  {
    return InLayout(event, UI_PlacementOf(control));
  }

  UiEventPlacement::UiEventPlacement(
    const CMauiControl* const control
  ) noexcept
    : mBefore(std::exchange(sHandling, UI_PlacementOf(control)))
  {}

  UiEventPlacement::~UiEventPlacement()
  {
    sHandling = mBefore;
  }

  void UI_DragStarts() noexcept
  {
    sDragged = sHandling;
  }

  SMauiEventData UI_EventForDrag(
    const SMauiEventData& event
  ) noexcept
  {
    return InLayout(event, sDragged);
  }
} // namespace moho
