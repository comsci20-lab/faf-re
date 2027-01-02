// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the player's own place and size for a part of the interface
// (Control:SetPlacement). A control and everything under it are drawn elsewhere and larger or smaller, and the mouse
// and the fingers find them there. Its layout stays the one that Lua set, so FAF's scripts and mods, which read it and
// slide panels in and out by it, see no difference: an event reaches them with its point in that layout, and so does a
// drag.
//
// UiTransition.h draws it, as the lasting part of what a transition does for a moment. A world view's 3D picture
// fills the place on the screen that the placement gives the view.
//
// The whole interface has a size of its own too (issue #1113, docs/graphics/RESOLUTION_AND_SIZE.md): a unit of it is
// UI_PixelsPerUnit() pixels of the picture. Lua sees units alone: the root frame is as many of them wide as fit into
// the picture, and events, GetMouseScreenPos and the world view's functions count in them. The engine's own code for
// the 3D view (camera, selection, orders, drags) counts in pixels.
//
// And it keeps off the edges that a phone's camera hole cuts into (the safe area): the root frame is only as large as
// what is left, and a unit's pixels are counted from its corner. A 3D view at the interface's edge, and a picture
// behind all of it, go on to the window's edge.

#include <cstddef>
#include <optional>

#include "moho/math/Vector2f.h"
#include "scfa/view/ScreenSpaces.h"

namespace moho
{
  class CMauiControl;
  struct SMauiEventData;

  /**
   * A point p of the layout is on the screen at p * scale + (x, y).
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
   * Pixels of the picture to a unit of the interface; 1 unless UI_SetPixelsPerUnit said otherwise. While the interface
   * is drawn in the window's pixels (InterfaceInWindow), those.
   */
  [[nodiscard]] float UI_PixelsPerUnit() noexcept;

  /**
   * Pixels of the window to a unit of the interface, for what is drawn at its size on the screen ahead of the frame.
   */
  [[nodiscard]] float UI_WindowPixelsPerUnit() noexcept;

  /**
   * How many of the window's pixels one of the picture's is wide, where the interface is drawn in them; else 1.
   */
  void UI_SetPictureEnlargement(float enlargement) noexcept;
  [[nodiscard]] float UI_PictureEnlargement() noexcept;

  /**
   * While `inWindow`, UI_PixelsPerUnit counts the window's pixels too (InterfaceInWindow).
   */
  void UI_CountInWindow(bool inWindow) noexcept;

  /**
   * How many of the pixels that the interface is drawn in now one of the picture's is wide, for what is known in those:
   * the mouse and the corners of a drag. 1 outside the frame.
   */
  [[nodiscard]] float UI_PicturePixelAsDrawn() noexcept;

  /**
   * A unit is so many of the window's pixels for all that is drawn and asked from here on, whatever the picture's
   * resolution is; without a value, one of the picture's, as in the original. The root frames keep their size in units:
   * CUIManager::SetPixelsPerUnit gives them the new one.
   */
  void UI_SetPixelsPerUnit(std::optional<float> pixels) noexcept;
  [[nodiscard]] bool UI_HasPixelsPerUnit() noexcept;

  /**
   * The edges of the picture that the interface keeps off, in the window's pixels (in the picture's where the interface
   * is drawn in those). CUIManager::SetSafeInsets gives the root frames their new size.
   */
  void UI_SetSafeInsets(const scfa::view::Insets& insets) noexcept;
  [[nodiscard]] const scfa::view::Insets& UI_SafeInsets() noexcept;

  /**
   * Where the whole interface is: its units among the pixels that are counted in now, from the corner of what the safe
   * area leaves.
   */
  [[nodiscard]] UiPlacement UI_InterfacePlacement() noexcept;

  /**
   * As many units as the root frame is wide and high in a picture of that many pixels.
   */
  [[nodiscard]] math::Vector2f UI_UnitsIn(float width, float height) noexcept;

  /**
   * `count` numbers, an x and a y in turn, from the units that Lua lays out in to the picture's pixels, which the touch
   * layer counts in: places, or the corners of boxes.
   */
  void UI_PlacesToScreen(float* numbers, std::size_t count) noexcept;

  /**
   * How many units past its layout a control goes on at each edge, over what the safe area takes there.
   */
  struct UiReach
  {
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;

    friend constexpr bool operator==(const UiReach&, const UiReach&) noexcept = default;
  };

  /**
   * That of a 3D view: at each edge where it lies at the interface's.
   */
  [[nodiscard]] UiReach UI_ReachOfView(CMauiControl& control);

  /**
   * That of a picture: at every edge where it lies behind the whole interface, else at none.
   */
  [[nodiscard]] UiReach UI_ReachOfPicture(CMauiControl& control);

  /**
   * Whether any control has one: all else here costs next to nothing until then.
   */
  [[nodiscard]] bool UI_HasPlacements() noexcept;

  /**
   * Where `control` is among the units of the interface: its own placement and those of the controls above it.
   */
  [[nodiscard]] UiPlacement UI_PlacementInUnits(const CMauiControl* control) noexcept;

  /**
   * Where `control` is on the screen, in pixels; without a control, a point of the screen stays what it is.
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
   * And back: the event `control` got, with its point on the screen.
   */
  [[nodiscard]] SMauiEventData UI_EventOnScreen(const CMauiControl* control, const SMauiEventData& event) noexcept;

  /**
   * While a control handles an event: a drag that starts meanwhile is that control's and has its points in the same
   * layout until it ends, also when the control is gone by then. Without a control they are the screen's.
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
