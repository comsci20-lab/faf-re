// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// FAF addition, not in the shipped binary: the Windows cursor the D3D10
// backend uses in place of a hardware cursor (CursorD3D10), shared by the
// Direct3D 12 and Vulkan backends. The engine takes it for every API but
// Direct3D 9 (moho::d3d_WindowsCursor).

#include <Windows.h>

#include <memory>
#include <vector>

namespace gpg::gal
{
  class CursorContext;
  class Texture;

  /**
   * Engine addition: `ren_CursorIconCache` (moho/render/GpuPathSettings.cpp). On, each cursor texture's icon is built
   * once and kept: building one reads the texture back from the GPU, which waits for the GPU to finish every frame in
   * flight, so a cursor that changes as it moves over units (any builder selected: build, reclaim, repair, assist,
   * capture) stalled the frame each time. Off, the icon is built at every change, as the D3D10 backend does.
   */
  extern bool gCursorIconCache;

  class WindowsCursor
  {
  public:
    /** True when the texture's locked bytes are R,G,B,A (else B,G,R,A, D3D9's order). */
    using RgbaQuery = bool (*)(Texture& texture);

    explicit WindowsCursor(
      RgbaQuery isRgba
    ) noexcept
      : mIsRgba(isRgba)
    {}
    WindowsCursor(const WindowsCursor&) = delete;
    WindowsCursor& operator=(const WindowsCursor&) = delete;
    ~WindowsCursor();

    void Destroy() noexcept;
    HCURSOR SetCursor(const CursorContext& context);
    HCURSOR InitCursor();
    int ShowCursor(bool show);

  private:
    /** One built icon of gCursorIconCache; `texture` expired = the texture is gone and `key` may name another. */
    struct CachedIcon
    {
      const Texture* key = nullptr;
      std::weak_ptr<Texture> texture;
      int hotspotX = 0;
      int hotspotY = 0;
      HICON icon = nullptr;
    };

    [[nodiscard]] HICON CachedIconFor(const CursorContext& context);
    void DropCachedIcons() noexcept;

    RgbaQuery mIsRgba = nullptr;
    HCURSOR mPreviousCursor = nullptr;
    HICON mCursorIcon = nullptr;
    bool mCursorIconOwned = false; // mCursorIcon isn't one of mIcons: SetCursor and Destroy free it
    std::vector<CachedIcon> mIcons;
  };
} // namespace gpg::gal
