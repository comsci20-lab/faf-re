// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/camera/CameraTrackingListener.h"

#include <exception>
#include <string>

#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Logging.h"
#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/render/camera/CameraImpl.h"
#include "moho/sim/CWldSession.h"

namespace moho
{
  /**
   * Imports `/lua/ui/game/tracking.lua` on the active world-session Lua state, fetches its `OnTrackUnit` field, wraps
   * it as a callable `LuaFunction`, and invokes it with `(event.mCameraName, event.mTransitionFlag)`.
   */
  void CameraTrackingListener::OnEvent(
    SCameraTracking event
  )
  {
    CWldSession* const activeSession = WLD_GetSession();
    if (activeSession == nullptr) {
      return;
    }

    LuaPlus::LuaState* const luaState = activeSession->mState;
    if (luaState == nullptr) {
      return;
    }

    const LuaPlus::LuaObject trackingModule = SCR_Import(luaState, "/lua/ui/game/tracking.lua");
    const LuaPlus::LuaObject onTrackUnitObj = trackingModule["OnTrackUnit"];
    LuaPlus::LuaFunction<> onTrackUnitFn(onTrackUnitObj);

    const std::string cameraNameStd = event.mCameraName.to_std();
    const bool transitionFlagBool = (event.mTransitionFlag != 0);

    try {
      onTrackUnitFn.Call_StringBool(cameraNameStd, transitionFlagBool);
    } catch (const std::exception& exception) {
      scfa::Warnf(
        "Failure running '/lua/ui/game/tracking.lua:OnTrackUnit': %s",
        exception.what() != nullptr ? exception.what() : "<unknown>"
      );
    } catch (...) {
      scfa::Warnf("Failure running '/lua/ui/game/tracking.lua:OnTrackUnit': %s", "<unknown>");
    }
  }

  namespace
  {
    /**
     * The engine constructs exactly one `CameraTrackingListener` for the process lifetime; every camera target-mode
     * transition is broadcast through this singleton's vtable slot 0 (`OnEvent`) to the Lua side.
     */
    [[nodiscard]] CameraTrackingListener& GlobalCameraTrackingListener() noexcept
    {
      static CameraTrackingListener sListener;
      return sListener;
    }

    /**
     * Constructs the process-global `CameraTrackingListener` instance during
     * CRT `__xc_a` static initialization.
     */
    [[maybe_unused]] const bool kCameraTrackingListenerStaticInit = []() noexcept {
      (void)GlobalCameraTrackingListener();
      return true;
    }();
  } // namespace

  /**
   * Makes `camera` the world camera by moving the process-global tracking listener's broadcaster node out of whichever
   * camera ring it currently sits in and re-inserting it directly before `camera`'s own node.
   */
  void func_SetWorldCamera(
    CameraImpl* const camera
  )
  {
    camera->AddListener(&GlobalCameraTrackingListener());
  }
} // namespace moho
