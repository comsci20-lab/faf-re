// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: see WindowsCursor.h.

#include "WindowsCursor.h"

#include <cstdint>

#include "BackendErrors.h"
#include "scfa/gal/CursorContext.hpp"
#include "scfa/gal/D3D9Utils.h"
#include "scfa/gal/Texture.hpp"
#if SCFA_PLATFORM_POSIX
#include "platform/posix/Win32WindowPosix.h" // the window system's cursor (issue #256)
#endif

namespace scfa::gal
{
  bool gCursorIconCache = true;

  namespace
  {
    // FAF's cursors are a few dozen; more than this means textures come and go, and the oldest icons are dropped.
    constexpr std::size_t kMaxCachedIcons = 128U;

    /**
     * A 32x32 colour cursor from the cursor texture, as the D3D10 backend's
     * `BuildCursorIcon` builds it: rows bottom-up, in the DIB's B,G,R,A order.
     */
    HICON BuildCursorIcon(
      const int hotspotX,
      const int hotspotY,
      Texture& texture,
      const bool rgbaSource
    )
    {
#if !SCFA_PLATFORM_WINDOWS
      // The window system makes the cursor (platform/posix/Win32WindowPosix.h, issue #256) from the
      // pixels as the DIB below holds them.
      if (platform::posix::gCreateCursorHook == nullptr) {
        return nullptr;
      }
      std::uint32_t cursorPixels[32U * 32U]{};
      void* const dibPixels = cursorPixels;
#else
      BITMAPV5HEADER bitmapInfo{};
      bitmapInfo.bV5Size = sizeof(BITMAPV5HEADER);
      bitmapInfo.bV5Width = 32L;
      bitmapInfo.bV5Height = 32L;
      bitmapInfo.bV5Planes = 1;
      bitmapInfo.bV5BitCount = 32;
      bitmapInfo.bV5Compression = BI_BITFIELDS;
      bitmapInfo.bV5RedMask = 0x00FF0000U;
      bitmapInfo.bV5GreenMask = 0x0000FF00U;
      bitmapInfo.bV5BlueMask = 0x000000FFU;
      bitmapInfo.bV5AlphaMask = 0xFF000000U;

      HDC const dc = ::GetDC(nullptr);
      void* dibPixels = nullptr;
      HBITMAP const colorBitmap = ::CreateDIBSection(
        dc, reinterpret_cast<const BITMAPINFO*>(&bitmapInfo), DIB_RGB_COLORS, &dibPixels, nullptr, 0U
      );
      ::ReleaseDC(nullptr, dc);
      if (colorBitmap == nullptr || dibPixels == nullptr) {
        return nullptr;
      }
#endif

      const RECT wholeSurface{};
      const TextureLockRect lock = texture.Lock(0, wholeSurface, static_cast<int>(MohoD3DLockFlags::ReadOnly));
      auto* const destination = static_cast<std::uint32_t*>(dibPixels);
      const auto* const sourceBytes = static_cast<const std::uint8_t*>(lock.bits);
      for (std::uint32_t y = 0U; y < 32U; ++y) {
        const auto* const sourceRow =
          reinterpret_cast<const std::uint32_t*>(sourceBytes + static_cast<std::size_t>(lock.pitch) * (31U - y));
        for (std::uint32_t x = 0U; x < 32U; ++x) {
          const std::uint32_t pixel = sourceRow[x];
          destination[y * 32U + x] = rgbaSource
            ? ((pixel & 0xFF00FF00U) | ((pixel & 0x000000FFU) << 16U) | ((pixel & 0x00FF0000U) >> 16U))
            : pixel;
        }
      }
      static_cast<void>(texture.Unlock(lock));

#if !SCFA_PLATFORM_WINDOWS
      return static_cast<HICON>(platform::posix::gCreateCursorHook(cursorPixels, hotspotX, hotspotY));
#else
      HBITMAP const maskBitmap = ::CreateBitmap(32, 32, 1U, 1U, nullptr);
      ICONINFO iconInfo{};
      iconInfo.fIcon = FALSE;
      iconInfo.xHotspot = static_cast<DWORD>(hotspotX);
      iconInfo.yHotspot = static_cast<DWORD>(hotspotY);
      iconInfo.hbmMask = maskBitmap;
      iconInfo.hbmColor = colorBitmap;
      HICON const icon = ::CreateIconIndirect(&iconInfo);
      ::DeleteObject(colorBitmap);
      ::DeleteObject(maskBitmap);
      return icon;
#endif
    }
  } // namespace

  WindowsCursor::~WindowsCursor()
  {
    Destroy();
  }

  void WindowsCursor::Destroy() noexcept
  {
    if (mCursorIcon != nullptr) {
      ::SetCursor(mPreviousCursor);
      if (mCursorIconOwned) {
        ::DestroyIcon(mCursorIcon);
      }
    }
    DropCachedIcons();
    mPreviousCursor = nullptr;
    mCursorIcon = nullptr;
    mCursorIconOwned = false;
  }

  void WindowsCursor::DropCachedIcons() noexcept
  {
    for (const CachedIcon& cached : mIcons) {
      if (cached.icon != nullptr) {
        ::DestroyIcon(cached.icon);
      }
    }
    mIcons.clear();
  }

  HICON WindowsCursor::CachedIconFor(
    const CursorContext& context
  )
  {
    const Texture* const key = context.texture_.get();
    for (const CachedIcon& cached : mIcons) {
      if (
        cached.key == key && cached.hotspotX == context.hotspotX_ && cached.hotspotY == context.hotspotY_ &&
        cached.texture.lock().get() == key
      ) {
        return cached.icon;
      }
    }

    // Icons of textures that are gone first, then the oldest, but never the one on screen: that one passes to
    // SetCursor's ownership and is freed when the cursor changes again.
    const auto release = [this](const CachedIcon& cached) {
      if (cached.icon == mCursorIcon) {
        mCursorIconOwned = true;
      } else if (cached.icon != nullptr) {
        ::DestroyIcon(cached.icon);
      }
    };
    std::erase_if(mIcons, [&release](const CachedIcon& cached) {
      if (!cached.texture.expired()) {
        return false;
      }
      release(cached);
      return true;
    });
    if (mIcons.size() >= kMaxCachedIcons) {
      release(mIcons.front());
      mIcons.erase(mIcons.begin());
    }

    HICON const icon = BuildCursorIcon(
      context.hotspotX_, context.hotspotY_, *context.texture_, mIsRgba != nullptr && mIsRgba(*context.texture_)
    );
    if (icon != nullptr) {
      mIcons.push_back(CachedIcon{key, context.texture_, context.hotspotX_, context.hotspotY_, icon});
    }
    return icon;
  }

  HCURSOR WindowsCursor::SetCursor(
    const CursorContext& context
  )
  {
    HICON icon = nullptr;
    bool owned = false;
    if (context.texture_ != nullptr) {
      if (gCursorIconCache) {
        icon = CachedIconFor(context);
      } else {
        icon = BuildCursorIcon(
          context.hotspotX_, context.hotspotY_, *context.texture_, mIsRgba != nullptr && mIsRgba(*context.texture_)
        );
        owned = true;
      }
    }
    HICON const previousIcon = mCursorIcon;
    const bool previousOwned = mCursorIconOwned;
    mCursorIcon = icon;
    mCursorIconOwned = owned && icon != nullptr;
    HCURSOR const previous = ::SetCursor(mCursorIcon);
    if (previousIcon == nullptr) {
      mPreviousCursor = previous;
    } else if (previousOwned && previousIcon != icon) {
      ::DestroyIcon(previousIcon);
    }
    return previous;
  }

  HCURSOR WindowsCursor::InitCursor()
  {
    if (mCursorIcon == nullptr) {
      backend::ThrowError("WindowsCursor.cpp", __LINE__, "cursor used before initialisation");
    }
    return ::SetCursor(mCursorIcon);
  }

  int WindowsCursor::ShowCursor(
    const bool show
  )
  {
    if (mCursorIcon == nullptr) {
      backend::ThrowError("WindowsCursor.cpp", __LINE__, "cursor used before initialisation");
    }
    return ShowWindowsCursor(show);
  }

  int ShowWindowsCursor(
    const bool show,
    const ShowCursorFunction showCursor
  )
  {
    constexpr int kMaxCalls = 16;
    const BOOL step = show ? TRUE : FALSE;
    int count = showCursor(step);
    // Already on that side before this call: take the step back, so the count doesn't grow at every request.
    if (show ? count > 0 : count < -1) {
      return showCursor(show ? FALSE : TRUE);
    }
    for (int calls = 1; calls < kMaxCalls && (show ? count < 0 : count >= 0); ++calls) {
      count = showCursor(step);
    }
    return count;
  }
} // namespace scfa::gal
