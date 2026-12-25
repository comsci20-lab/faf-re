// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/textures/DeviceExitListener.h"

#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/textures/CD3DBatchTexture.h"

namespace moho
{
  namespace
  {
    constexpr std::uint32_t kDeviceEventTypeExit = 1u;
  } // namespace

  /**
   * The initializer only registers the destructor with `atexit` (the null
   * pointer is already in .bss); the destructor deletes a listener still
   * alive at exit without clearing the slot, which is `~scoped_ptr`.
   */
  std::unique_ptr<DeviceExitListener> sDeviceExitListener;

  /**
   * Starts with an empty texture list and subscribes to the D3D device.
   */
  DeviceExitListener::DeviceExitListener()
  {
    D3D_GetDevice()->AddListener(this);
  }

  /**
   * `delete listener` in full: `mTrackedTextures` unlinks, the vptr drops to
   * the `Listener` base's, the node unlinks, then `operator delete`.
   */
  DeviceExitListener::~DeviceExitListener() = default;

  /**
   * On device-exit events, drops cached texture-sheet handles for all tracked
   * batch textures and destroys the global listener instance.
   */
  void DeviceExitListener::OnEvent(
    const SD3DDeviceEvent& event
  )
  {
    if (event.mEventType != kDeviceEventTypeExit || !event.mShouldReleaseTextures) {
      return;
    }

    for (CD3DBatchTexture* const texture : mTrackedTextures.owners()) {
      texture->ResetTextureSheet();
    }

    sDeviceExitListener.reset();
  }
} // namespace moho
