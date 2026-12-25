// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/math/AxisAlignedBounds.h"
#include "moho/sim/IdleUnitSelector.h"

#include <cstddef>
#include <cstdint>

#include "moho/collision/CColPrimitiveBox3f.h"
#include "moho/entity/UserEntity.h"
#include "moho/mesh/Mesh.h"
#include "moho/render/camera/CameraImpl.h"
#include "moho/sim/CWldSession.h"
#include "moho/unit/Broadcaster.h"
#include "moho/math/AxisAlignedBox3.h"
#include "moho/math/Box3.h"

namespace moho
{
  namespace
  {
    /**
     * The test `OnEvent` uses to decide the selection changed. Both empty is the same, one empty is different;
     * otherwise every entry of `lhs` is compared with every entry of `rhs` and any mismatch is a difference.
     */
    [[nodiscard]] bool HoldTheSameUnit(
      const WeakSet<UserEntity>& lhs,
      const WeakSet<UserEntity>& rhs
    )
    {
      const bool lhsEmpty = lhs.begin() == lhs.end();
      if (lhsEmpty && rhs.begin() == rhs.end()) {
        return true;
      }
      if ((lhs.begin() == lhs.end()) != (rhs.begin() == rhs.end())) {
        return false;
      }

      for (UserEntity* const left : lhs) {
        for (UserEntity* const right : rhs) {
          if (left != right) {
            return false;
          }
        }
      }
      return true;
    }

    IdleUnitSelector& GlobalIdleUnitSelector() noexcept;
  } // namespace

  /**
   * `mIdleSet` comes up empty and the focus cycle at step 0.
   */
  IdleUnitSelector::IdleUnitSelector()
    : mIdleSet()
    , mFocusStep(0)
  {}

  /**
   * `mIdleSet`'s destructor (full-range erase, free the head), then the `Listener` base's unlink; the body itself is
   * empty.
   */
  IdleUnitSelector::~IdleUnitSelector() = default;

  /**
   * Subscribes this listener to the session's selection broadcaster.
   */
  void IdleUnitSelector::AttachToSessionListenerLane(
    CWldSession* const session
  )
  {
    session->mSelectionBroadcaster.AddListener(this);
  }

  /**
   * Detaches this idle-selector listener node from its current lane and
   * leaves it self-linked.
   */
  void IdleUnitSelector::DetachFromSessionListenerLane(
    CWldSession* const
  )
  {
    ListUnlink();
  }

  /**
   * `this` is the `Listener` sub-object. Unless the new selection holds the same unit as the cycle's copy, the
   * copy is cleared (the set's whole-tree erase) and the cycle restarts.
   */
  void IdleUnitSelector::OnEvent(
    const SSelectionEvent event
  )
  {
    if (HoldTheSameUnit(mIdleSet, *event.mCurrentSelection)) {
      return;
    }

    mIdleSet.Clear();
    mFocusStep = 0;
  }

  void IdleUnitSelector::CycleCameraFocus(
    const WeakSet<UserEntity>& selection,
    CameraImpl* const camera
  )
  {
    IdleUnitSelector& selector = GlobalIdleUnitSelector();
    switch (selector.mFocusStep) {
    case 0:
      selector.mFocusStep = 1;
      selector.mIdleSet = selection;
      return;

    case 1:
      camera->TargetEntities(selection, false, camera->CameraGetTargetZoom(), 0.0f);
      selector.mFocusStep = 2;
      return;

    case 2: {
      UserEntity* const first = *selection.begin();
      MeshInstance* const meshInstance = first->mMeshInstance;
      const moho::math::Box3f* meshBox = &Invalid<moho::math::Box3f>();
      if (meshInstance != nullptr) {
        meshInstance->UpdateInterpolatedFields();
        meshBox = &meshInstance->box;
      }
      const moho::math::Box3f orientedBox(*meshBox);
      moho::math::AxisAlignedBox3f frameBox{};
      frameBox = moho::AxisAlignedBoundsFromBox(orientedBox);

      camera->TargetBox(frameBox, 0.0f);
      camera->TargetNothing();
      selector.mFocusStep = 1;
      return;
    }

    default:
      return;
    }
  }

  namespace
  {
    /**
     * The engine constructs exactly one `IdleUnitSelector` for the process lifetime, matching the sibling
     * `SelectionListener`/`PauseListener` singletons.
     */
    IdleUnitSelector& GlobalIdleUnitSelector() noexcept
    {
      static IdleUnitSelector sSelector;
      return sSelector;
    }

    /**
     * Constructs the process-global `IdleUnitSelector` instance and registers
     * it with the world-session loader's teardown/attach callback vector,
     * exactly matching `SelectionListener`'s `kSelectionListenerStaticInit`
     * shape.
     */
    [[maybe_unused]] const bool kIdleUnitSelectorStaticInit = []() noexcept {
      IdleUnitSelector& selector = GlobalIdleUnitSelector();
      (void)WLD_AddOnTeardownCallback(static_cast<ISessionListener*>(&selector));
      return true;
    }();
  } // namespace
} // namespace moho
