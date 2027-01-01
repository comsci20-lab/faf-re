// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the player's own place and size for a part of the interface
// (Control:SetPlacement). A control and everything under it are drawn elsewhere and larger or smaller, and the mouse
// and the fingers find them there. Its layout stays the one that Lua set, so FAF's scripts and mods, which read it and
// slide panels in and out by it, see no difference: an event reaches them with its point in that layout, and so does a
// drag.
//
// UiTransition.h draws it, as the lasting part of what a transition does for a moment. A world view's 3D picture is
// neither moved nor scaled.

#include "moho/math/Vector2f.h"

namespace moho
{
  class CMauiControl;
  struct SMauiEventData;

  /**
   * A point p of the layout is on the screen at p * scale + (x, y), in pixels.
   */
  struct UiPlacement
  {
    float mScale = 1.0f;
    float mX = 0.0f;
    float mY = 0.0f;

    [[nodiscard]] bool IsHome() const noexcept
    {
      return mScale == 1.0f && mX == 0.0f && mY == 0.0f;
    }
    [[nodiscard]] math::Vector2f ToScreen(
      const float x,
      const float y
    ) const noexcept
    {
      return math::Vector2f(x * mScale + mX, y * mScale + mY);
    }
    [[nodiscard]] math::Vector2f ToLayout(
      const float x,
      const float y
    ) const noexcept
    {
      return math::Vector2f((x - mX) / mScale, (y - mY) / mScale);
    }
    /**
     * This one, and then `outer`, that of a control above it.
     */
    [[nodiscard]] UiPlacement Under(
      const UiPlacement& outer
    ) const noexcept
    {
      return UiPlacement{mScale * outer.mScale, mX * outer.mScale + outer.mX, mY * outer.mScale + outer.mY};
    }
  };

  /**
   * Whether any control has one: all else here costs nothing until then.
   */
  [[nodiscard]] bool UI_HasPlacements() noexcept;

  /**
   * The one of `control`, its own and those of the controls above it together.
   */
  [[nodiscard]] UiPlacement UI_PlacementOf(const CMauiControl* control) noexcept;

  /**
   * Whether the point of the screen lies on `control`, as CMauiControl::HitTest asks for one of the layout.
   */
  [[nodiscard]] bool UI_HitsOnScreen(CMauiControl* control, float x, float y);

  /**
   * `event` as `control` gets it: with its point in the layout.
   */
  [[nodiscard]] SMauiEventData UI_EventInLayout(const CMauiControl* control, const SMauiEventData& event) noexcept;

  /**
   * While a control handles an event: a drag that starts meanwhile is that control's and has its points in the same
   * layout until it ends, also when the control is gone by then.
   */
  class UiEventPlacement
  {
  public:
    explicit UiEventPlacement(const CMauiControl* control) noexcept;
    ~UiEventPlacement();
    UiEventPlacement(const UiEventPlacement&) = delete;
    UiEventPlacement& operator=(const UiEventPlacement&) = delete;

  private:
    UiPlacement mBefore;
  };

  /**
   * A drag starts (func_PostDragger).
   */
  void UI_DragStarts() noexcept;

  /**
   * `event` as the drag gets it.
   */
  [[nodiscard]] SMauiEventData UI_EventForDrag(const SMauiEventData& event) noexcept;
} // namespace moho
