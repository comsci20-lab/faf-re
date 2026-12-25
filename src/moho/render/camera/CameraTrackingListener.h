// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/containers/String.h"
#include "moho/misc/Listener.h"

namespace moho
{
  /**
   * Camera-tracking event payload.
   */
  struct SCameraTracking
  {
    fa::string mCameraName{};         // 28 bytes
    std::uint8_t mTransitionFlag = 0; // 1 byte (padded to 4 on the stack)
  };

  /**
   * moho::CameraTrackingListener
   *
   * The override is by-value-`event`, but because `SCameraTracking` is a POD of
   * `{ fa::string + uint8_t }`, MSVC passes its members member-wise on the
   * stack: 28 bytes of string + 4-byte padded bool = 32-byte `ret 0x20`
   * cleanup. The override is named `OnEvent` to match the engine-wide
   * `Listener<T>` contract.
   *
   * The runtime payload is forwarded to the Lua side at
   * `/lua/ui/game/tracking.lua:OnTrackUnit(cameraName, transitionFlag)`.
   */
  class CameraTrackingListener : public Listener<SCameraTracking>
  {
  public:
    /**
     * Initializes the listener's broadcaster lane to the self-linked sentinel
     * state via `Listener<SCameraTracking>::Listener()`.
     */
    CameraTrackingListener() noexcept = default;

    CameraTrackingListener(const CameraTrackingListener&) = delete;
    CameraTrackingListener& operator=(const CameraTrackingListener&) = delete;

    /**
     * Looks up `/lua/ui/game/tracking.lua:OnTrackUnit` on the active world session's Lua state and invokes it with
     * `(event.mCameraName, event.mTransitionFlag)`.
     */
    void OnEvent(SCameraTracking event) override;
  };
} // namespace moho
