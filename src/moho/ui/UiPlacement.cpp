// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (see UiPlacement.h).

#include "moho/ui/UiPlacement.h"

#include <cmath>
#include <optional>
#include <utility>

#include "moho/ui/UiRuntimeTypes.h"
#include "moho/ui/UiTransition.h"

namespace moho
{
  namespace
  {
    UiPlacement sHandling;               // of the control that handles an event now
    UiPlacement sDragged;                // of the one whose drag runs
    std::optional<float> sPixelsPerUnit; // of the window; none: a unit is a pixel of the picture
    float sEnlargement = 1.0f;           // of the picture in the window
    bool sCountsInWindow = false;
    scfa::view::Insets sSafeInsets; // the pixels at the edges that the interface keeps off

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

    /**
     * How many units the safe area takes at each edge; all of it is none on most displays.
     */
    [[nodiscard]] UiReach TakenUnits() noexcept
    {
      const float pixels = UI_WindowPixelsPerUnit();
      return {
        static_cast<float>(sSafeInsets.left) / pixels,
        static_cast<float>(sSafeInsets.top) / pixels,
        static_cast<float>(sSafeInsets.right) / pixels,
        static_cast<float>(sSafeInsets.bottom) / pixels
      };
    }

    [[nodiscard]] bool TakesNothing() noexcept
    {
      return sSafeInsets == scfa::view::Insets{};
    }

    /**
     * A place beside the interface, on what the safe area takes, is at its nearest edge: a finger there means what lies
     * at that edge.
     */
    [[nodiscard]] float AtEdge(
      const float place,
      const float size,
      const float before,
      const float after
    ) noexcept
    {
      if (place < 0.0f && place >= -before) {
        return 0.0f;
      }
      return place >= size && place < size + after ? std::nextafter(size, 0.0f) : place;
    }

    /**
     * Which of a control's edges lie at the interface's.
     */
    struct AtEdges
    {
      bool left = false;
      bool top = false;
      bool right = false;
      bool bottom = false;
    };

    [[nodiscard]] AtEdges EdgesOf(
      CMauiControl& control
    )
    {
      if (TakesNothing() || control.mRootFrame == nullptr || !UI_PlacementInUnits(&control).IsHome()) {
        return {};
      }
      constexpr float kSame = 0.5f; // of a unit: a layout computes its edges
      CMauiControl& frame = *control.mRootFrame;
      const auto at = [&control, &frame](const CMauiControl::LayoutField edge) {
        return std::fabs(control.Layout(edge) - frame.Layout(edge)) < kSame;
      };
      return {
        at(CMauiControl::kLayoutLeft),
        at(CMauiControl::kLayoutTop),
        at(CMauiControl::kLayoutRight),
        at(CMauiControl::kLayoutBottom)
      };
    }
  } // namespace

  void UI_SetSafeInsets(
    const scfa::view::Insets& insets
  ) noexcept
  {
    sSafeInsets = insets;
  }

  const scfa::view::Insets& UI_SafeInsets() noexcept
  {
    return sSafeInsets;
  }

  UiPlacement UI_InterfacePlacement() noexcept
  {
    const float pixels = UI_PixelsPerUnit();
    if (TakesNothing()) {
      return {pixels, 0.0f, 0.0f};
    }
    const float counted = pixels / UI_WindowPixelsPerUnit(); // 1, or the window's pixels in the picture's
    return {pixels, static_cast<float>(sSafeInsets.left) * counted, static_cast<float>(sSafeInsets.top) * counted};
  }

  math::Vector2f UI_UnitsIn(
    const float width,
    const float height
  ) noexcept
  {
    const float pixels = UI_PixelsPerUnit();
    const UiReach taken = TakenUnits();
    return {width / pixels - (taken.left + taken.right), height / pixels - (taken.top + taken.bottom)};
  }

  void UI_PlacesToScreen(
    float* const numbers,
    const std::size_t count
  ) noexcept
  {
    const UiPlacement place = UI_InterfacePlacement();
    for (std::size_t at = 0; at + 1 < count; at += 2) {
      const math::Vector2f corner = place.ToScreen(numbers[at], numbers[at + 1]);
      numbers[at] = corner.x;
      numbers[at + 1] = corner.y;
    }
  }

  UiReach UI_ReachOfView(
    CMauiControl& control
  )
  {
    const AtEdges at = EdgesOf(control);
    const UiReach taken = TakenUnits();
    return {
      at.left ? taken.left : 0.0f,
      at.top ? taken.top : 0.0f,
      at.right ? taken.right : 0.0f,
      at.bottom ? taken.bottom : 0.0f
    };
  }

  UiReach UI_ReachOfPicture(
    CMauiControl& control
  )
  {
    const AtEdges at = EdgesOf(control);
    return at.left && at.top && at.right && at.bottom ? TakenUnits() : UiReach{};
  }

  float UI_PixelsPerUnit() noexcept
  {
    if (sCountsInWindow) {
      return UI_WindowPixelsPerUnit();
    }
    return sPixelsPerUnit ? *sPixelsPerUnit / sEnlargement : 1.0f;
  }

  float UI_WindowPixelsPerUnit() noexcept
  {
    return sPixelsPerUnit.value_or(sEnlargement);
  }

  void UI_SetPictureEnlargement(
    const float enlargement
  ) noexcept
  {
    sEnlargement = enlargement;
  }

  void UI_CountInWindow(
    const bool inWindow
  ) noexcept
  {
    sCountsInWindow = inWindow;
  }

  float UI_PicturePixelAsDrawn() noexcept
  {
    return sCountsInWindow ? sEnlargement : 1.0f;
  }

  void UI_SetPixelsPerUnit(
    const std::optional<float> pixels
  ) noexcept
  {
    sPixelsPerUnit = pixels;
  }

  bool UI_HasPixelsPerUnit() noexcept
  {
    return sPixelsPerUnit.has_value();
  }

  float UI_PictureEnlargement() noexcept
  {
    return sEnlargement;
  }

  UiPlacement UI_PlacementOf(
    const CMauiControl* const control
  ) noexcept
  {
    if (control == nullptr) {
      return UiPlacement{};
    }
    return UI_PlacementInUnits(control).Under(UI_InterfacePlacement());
  }

  UiPlacement UI_PlacementInUnits(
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
    if (TakesNothing()) {
      if (!UI_HasPlacements()) {
        const float pixels = UI_PixelsPerUnit();
        return control->HitTest(x / pixels, y / pixels);
      }
      const math::Vector2f at = UI_PlacementOf(control).ToLayout(x, y);
      return control->HitTest(at.x, at.y);
    }
    math::Vector2f at = UI_InterfacePlacement().ToLayout(x, y);
    if (CMauiControl* const frame = control->mRootFrame; frame != nullptr) {
      const UiReach taken = TakenUnits();
      at.x = AtEdge(at.x, frame->Layout(CMauiControl::kLayoutWidth), taken.left, taken.right);
      at.y = AtEdge(at.y, frame->Layout(CMauiControl::kLayoutHeight), taken.top, taken.bottom);
    }
    at = UI_PlacementInUnits(control).ToLayout(at.x, at.y);
    return control->HitTest(at.x, at.y);
  }

  SMauiEventData UI_EventInLayout(
    const CMauiControl* const control,
    const SMauiEventData& event
  ) noexcept
  {
    return InLayout(event, UI_PlacementOf(control));
  }

  SMauiEventData UI_EventOnScreen(
    const CMauiControl* const control,
    const SMauiEventData& event
  ) noexcept
  {
    SMauiEventData onScreen = event;
    const math::Vector2f at = UI_PlacementOf(control).ToScreen(event.mMousePos.x, event.mMousePos.y);
    onScreen.mMousePos.x = at.x;
    onScreen.mMousePos.y = at.y;
    return onScreen;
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
