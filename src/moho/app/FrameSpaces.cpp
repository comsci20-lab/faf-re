// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/app/FrameSpaces.h"

#include <cstdint>
#include <optional>
#include <utility>

#include <Windows.h>

#include "moho/app/AppRuntimeTypes.h"
#include "platform/shell/gdicmn.h"
#include "platform/shell/window.h"
#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/DeviceContext.hpp"
#include "scfa/gal/Head.hpp"

namespace
{
  using scfa::view::Area;
  using scfa::view::Extent;
  using scfa::view::Point;
  using scfa::view::ScreenSpaces;

  ScreenSpaces sSpaces;

  /**
   * The mouse buttons that were pressed on a bar and are still down (platform::window::ButtonsDown).
   */
  std::uint32_t sPressedOnBar = 0;

  /**
   * The spaces of head 0 as the device and the window are now; no value while the window has no area (minimized).
   */
  [[nodiscard]] std::optional<ScreenSpaces> SpacesNow()
  {
    const scfa::gal::DeviceContext* const context =
      scfa::gal::Device::IsReady() ? scfa::gal::Device::GetInstance()->GetDeviceContext() : nullptr;
    if (context == nullptr || context->GetHeadCount() < 1) {
      return ScreenSpaces{};
    }
    const scfa::gal::Head& head = context->GetHead(0);
    const Extent picture{static_cast<int>(head.mWidth), static_cast<int>(head.mHeight)};
    if (!head.mFitted) {
      return ScreenSpaces(picture, picture);
    }
    // What the renderers ask for the size of the images that the picture is fitted into.
    RECT client{};
    if (::GetClientRect(static_cast<HWND>(head.mWindow), &client) == FALSE || client.right <= 0 || client.bottom <= 0) {
      return std::nullopt;
    }
    return ScreenSpaces({static_cast<int>(client.right), static_cast<int>(client.bottom)}, picture);
  }

  [[nodiscard]] std::uint32_t DownBit(
    const int button
  )
  {
    switch (button) {
    case platform::window::kButtonLeft:
      return platform::window::kLeftDown;
    case platform::window::kButtonMiddle:
      return platform::window::kMiddleDown;
    default:
      return platform::window::kRightDown;
    }
  }

  /**
   * The main window's, whose client area the picture's window fills.
   */
  [[nodiscard]] HWND FrameHandle()
  {
    return reinterpret_cast<HWND>(static_cast<std::uintptr_t>(moho::sMainWindow->GetHandle()));
  }

  /**
   * An area of the window's pixels on the screen, in the window system's units, for a window whose corner is there.
   */
  [[nodiscard]] RECT AreaOnScreen(
    const POINT corner,
    const Area& pixels
  )
  {
    const Point from{static_cast<int>(corner.x), static_cast<int>(corner.y)};
    const Area area = scfa::view::ToScreenUnits(pixels, from, platform::window::PixelsPerUnitAt(from.x, from.y));
    return {area.x, area.y, area.x + area.width, area.y + area.height};
  }
} // namespace

namespace moho
{
  const ScreenSpaces& APP_ScreenSpaces() noexcept
  {
    return sSpaces;
  }

  void APP_MakeScreenSpaces()
  {
    const std::optional<ScreenSpaces> now = SpacesNow();
    if (!now || *now == sSpaces) {
      return;
    }
    sSpaces = *now;
    if (sSpaces.Fitted()) {
      const Area area = sSpaces.PictureArea();
      scfa::Logf(
        "display: a picture of %dx%d stands at %d,%d %dx%d in the window of %dx%d; the display keeps its mode",
        sSpaces.Picture().width,
        sSpaces.Picture().height,
        area.x,
        area.y,
        area.width,
        area.height,
        sSpaces.Window().width,
        sSpaces.Window().height
      );
    }
  }

  bool APP_MouseToPicture(
    platform::window::Event& event
  )
  {
    using platform::window::EventType;
    const Point place{event.x, event.y};
    const bool onBar = sSpaces.Fitted() && !sSpaces.ShowsPicture(place);
    const std::uint32_t bit = DownBit(event.button);
    switch (event.type) {
    case EventType::MouseDown:
      if (onBar) {
        sPressedOnBar |= bit;
        return false;
      }
      sPressedOnBar &= ~bit;
      break;
    case EventType::MouseUp:
      if ((std::exchange(sPressedOnBar, sPressedOnBar & ~bit) & bit) != 0) {
        return false;
      }
      break;
    case EventType::MouseWheel:
      if (onBar) {
        return false;
      }
      break;
    case EventType::MouseMove:
      break;
    default:
      return true;
    }
    const Point pixel = sSpaces.ToPicture(place);
    event.x = pixel.x;
    event.y = pixel.y;
    event.buttonsDown &= ~sPressedOnBar;
    return true;
  }

  bool APP_CursorInPicture(
    int& x,
    int& y
  )
  {
    if (sMainWindow == nullptr) {
      return false;
    }
    Point place;
#if SCFA_PLATFORM_POSIX
    // Wayland has no cursor position on the desktop.
    if (!platform::window::GetMousePosition(sMainWindow->GetPlatformWindow(), place.x, place.y)) {
      return false;
    }
#else
    // The game stays up behind another program's window, whose cursor may well be there.
    const ShellPoint cursor = ShellGetMousePosition();
    POINT client{cursor.x, cursor.y};
    if (!platform::window::HasKeyboardFocus() || ::ScreenToClient(FrameHandle(), &client) == FALSE) {
      return false;
    }
    place = {static_cast<int>(client.x), static_cast<int>(client.y)};
    const Extent window = sSpaces.Window();
    if (place.x < 0 || place.y < 0 || place.x >= window.width || place.y >= window.height) {
      return false;
    }
#endif
    const Point pixel = sSpaces.ToNearestInPicture(place);
    x = pixel.x;
    y = pixel.y;
    return true;
  }

  void APP_PlaceTextInput(
    const Area& picture,
    const bool always
  )
  {
    if (sMainWindow == nullptr) {
      return;
    }
    // The window's display scale counts too: SDL takes the area in window units, which change with it while the area's
    // pixels don't.
    static Area sLastArea;
    static float sLastScale = 0.0f;
    platform::window::Handle const window = sMainWindow->GetPlatformWindow();
    const Area area = sSpaces.AreaInWindow(picture);
    const float scale = platform::window::DisplayScale(window);
    if (always || area != sLastArea || scale != sLastScale) {
      sLastArea = area;
      sLastScale = scale;
      platform::window::SetTextInputArea(window, area.x, area.y, area.width, area.height);
    }
  }

  void APP_LockCursor()
  {
    if (sMainWindow == nullptr) {
      return;
    }
    RECT area{};
    if (sSpaces.Fitted()) {
      POINT corner{};
      (void)::ClientToScreen(FrameHandle(), &corner);
      area = AreaOnScreen(corner, sSpaces.PictureArea());
    } else {
      RECT window{}; // its corner is in the window system's units, its size in pixels
      if (::GetWindowRect(FrameHandle(), &window) == FALSE) {
        return;
      }
      area = AreaOnScreen(
        {window.left, window.top},
        {0, 0, static_cast<int>(window.right - window.left), static_cast<int>(window.bottom - window.top)}
      );
    }
    (void)::ClipCursor(&area);
  }

  float APP_CursorEnlargement()
  {
    POINT corner{};
    if (sSpaces.Fitted() && sMainWindow != nullptr) {
      (void)::ClientToScreen(FrameHandle(), &corner);
      return sSpaces.Enlargement() / platform::window::PixelsPerUnitAt(corner.x, corner.y);
    }
    return 1.0f;
  }
} // namespace moho
