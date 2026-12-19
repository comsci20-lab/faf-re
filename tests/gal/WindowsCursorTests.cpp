// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// The Windows cursor of the Direct3D 12 and Vulkan backends (backends/common/WindowsCursor.h): with
// ren_CursorIconCache on, a cursor texture is locked (on D3D12 a read-back that waits for the GPU) once per texture
// and hotspot, not at every cursor change; off, at every change as before.

#include <gtest/gtest.h>

#include <windows.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "scfa/gal/CursorContext.hpp"
#include "scfa/gal/Texture.hpp"
#include "scfa/gal/backends/common/WindowsCursor.h"

namespace
{
  /** A 32x32 cursor texture in memory that counts its locks. */
  class FakeCursorTexture final : public scfa::gal::Texture
  {
  public:
    explicit FakeCursorTexture(
      const std::uint32_t colour
    )
      : mPixels(32U * 32U, colour)
    {}
    ~FakeCursorTexture() override = default;

    scfa::gal::TextureContext* GetContext() override
    {
      return nullptr;
    }

    scfa::gal::TextureLockRect Lock(
      const int level,
      const RECT&,
      const int flags
    ) override
    {
      ++locks;
      scfa::gal::TextureLockRect lock;
      lock.flags = flags;
      lock.level = level;
      lock.pitch = 32 * 4;
      lock.bits = mPixels.data();
      return lock;
    }

    int Unlock(
      scfa::gal::TextureLockRect
    ) override
    {
      return 0;
    }

    int Unlock(
      int
    ) override
    {
      return 0;
    }

    void SaveToBuffer(
      scfa::MemBuffer<char>*
    ) override
    {}

    int locks = 0;

  private:
    std::vector<std::uint32_t> mPixels;
  };

  bool IsRgba(
    scfa::gal::Texture&
  )
  {
    return false;
  }

  /** Sets gCursorIconCache for one test and puts the old value back. */
  class CursorCacheSwitch
  {
  public:
    explicit CursorCacheSwitch(
      const bool on
    )
      : mOld(scfa::gal::gCursorIconCache)
    {
      scfa::gal::gCursorIconCache = on;
    }
    ~CursorCacheSwitch()
    {
      scfa::gal::gCursorIconCache = mOld;
    }

  private:
    bool mOld;
  };

  void Show(
    scfa::gal::WindowsCursor& cursor,
    const std::shared_ptr<scfa::gal::Texture>& texture,
    const int hotspotX = 0,
    const int hotspotY = 0
  )
  {
    scfa::gal::CursorContext context;
    context.hotspotX_ = hotspotX;
    context.hotspotY_ = hotspotY;
    context.texture_ = texture;
    (void)cursor.SetCursor(context);
  }
} // namespace

TEST(
  GalWindowsCursor,
  CacheOnReadsEachTextureOnce
)
{
  const CursorCacheSwitch on(true);
  scfa::gal::WindowsCursor cursor(&IsRgba);
  auto build = std::make_shared<FakeCursorTexture>(0xFF00FF00U);
  auto reclaim = std::make_shared<FakeCursorTexture>(0xFFFF0000U);

  // The cursor going back and forth between two images, as it does over units with an engineer selected.
  for (int i = 0; i < 5; ++i) {
    Show(cursor, build);
    Show(cursor, reclaim);
  }
  EXPECT_EQ(build->locks, 1);
  EXPECT_EQ(reclaim->locks, 1);
  cursor.Destroy();
}

TEST(
  GalWindowsCursor,
  CacheOffReadsAtEveryChange
)
{
  const CursorCacheSwitch off(false);
  scfa::gal::WindowsCursor cursor(&IsRgba);
  auto build = std::make_shared<FakeCursorTexture>(0xFF00FF00U);
  auto reclaim = std::make_shared<FakeCursorTexture>(0xFFFF0000U);

  for (int i = 0; i < 5; ++i) {
    Show(cursor, build);
    Show(cursor, reclaim);
  }
  EXPECT_EQ(build->locks, 5);
  EXPECT_EQ(reclaim->locks, 5);
  cursor.Destroy();
}

TEST(
  GalWindowsCursor,
  HotspotIsPartOfTheKey
)
{
  const CursorCacheSwitch on(true);
  scfa::gal::WindowsCursor cursor(&IsRgba);
  auto image = std::make_shared<FakeCursorTexture>(0xFF0000FFU);

  Show(cursor, image, 0, 0);
  Show(cursor, image, 16, 16);
  Show(cursor, image, 0, 0);
  Show(cursor, image, 16, 16);
  EXPECT_EQ(image->locks, 2);
  cursor.Destroy();
}

TEST(
  GalWindowsCursor,
  TextureThatIsGoneIsNotReused
)
{
  const CursorCacheSwitch on(true);
  scfa::gal::WindowsCursor cursor(&IsRgba);
  auto first = std::make_shared<FakeCursorTexture>(0xFF00FF00U);
  auto other = std::make_shared<FakeCursorTexture>(0xFFFF0000U);
  Show(cursor, first);
  Show(cursor, other);
  first.reset(); // gone: its cached icon must not answer for a texture made later

  for (int i = 0; i < 4; ++i) {
    auto next = std::make_shared<FakeCursorTexture>(0xFF0000FFU);
    Show(cursor, next);
    Show(cursor, next);
    EXPECT_EQ(next->locks, 1) << "round " << i;
    Show(cursor, other);
  }
  EXPECT_EQ(other->locks, 1);
  cursor.Destroy();
}

TEST(
  GalWindowsCursor,
  DestroyDropsTheCache
)
{
  const CursorCacheSwitch on(true);
  scfa::gal::WindowsCursor cursor(&IsRgba);
  auto image = std::make_shared<FakeCursorTexture>(0xFF00FF00U);

  Show(cursor, image);
  cursor.Destroy(); // the device goes away
  Show(cursor, image);
  EXPECT_EQ(image->locks, 2);
  cursor.Destroy();
}

TEST(
  GalWindowsCursor,
  SwitchTurnedOnAndOffKeepsShowing
)
{
  scfa::gal::WindowsCursor cursor(&IsRgba);
  auto build = std::make_shared<FakeCursorTexture>(0xFF00FF00U);
  auto reclaim = std::make_shared<FakeCursorTexture>(0xFFFF0000U);
  {
    const CursorCacheSwitch on(true);
    Show(cursor, build);
  }
  {
    const CursorCacheSwitch off(false);
    Show(cursor, reclaim);
    Show(cursor, build);
  }
  {
    const CursorCacheSwitch on(true);
    Show(cursor, build); // cached from the first call
    Show(cursor, reclaim);
  }
  EXPECT_EQ(build->locks, 2);
  EXPECT_EQ(reclaim->locks, 2);
  cursor.Destroy();
}
