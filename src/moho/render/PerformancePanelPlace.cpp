// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: see the header.

#include "moho/render/PerformancePanelPlace.h"

#include <utility>

#include "moho/console/CConCommand.h"
#include "moho/console/CConFunc.h"
#include "moho/render/PerformanceHooks.h"

namespace moho::perfpanel
{
  namespace
  {
    // A script of the simulation can call this too, so it only asks: the reset waits for a lock and writes a file.
    CConFunc gCConFunc_ren_PerformancePanelReset(
      "ren_PerformancePanelReset",
      "Puts the performance panel back to its own place, after it was moved by the dots beside its arrow. So does a "
      "double click on the dots.",
      [](const fa::vector<fa::string>&) {
        gPlaceResetAsked.store(true, std::memory_order_release);
      }
    );
  } // namespace

  std::optional<Place> PanelPlace::Get(
    PlaceStore& store
  )
  {
    const std::lock_guard lock(mMutex);
    if (!std::exchange(mRead, true)) {
      mPlace = store.Read();
    }
    return mPlace;
  }

  void PanelPlace::Take(
    const float x,
    const float y,
    const Corner corner
  )
  {
    const std::lock_guard lock(mMutex);
    mDrag.emplace(x, y, corner);
  }

  void PanelPlace::Move(
    const float x,
    const float y,
    const Size panel,
    const Size screen
  )
  {
    const std::lock_guard lock(mMutex);
    if (!mDrag) {
      return;
    }
    if (const std::optional<Place> place = mDrag->To(x, y, panel, screen)) {
      mPlace = place;
    }
  }

  void PanelPlace::LetGo(
    PlaceStore& store
  )
  {
    std::optional<Place> moved;
    {
      const std::lock_guard lock(mMutex);
      if (mDrag && mDrag->Moved()) {
        moved = mPlace;
      }
      mDrag.reset();
    }
    if (moved) {
      store.Keep(moved);
    }
  }

  void PanelPlace::Reset(
    PlaceStore& store
  )
  {
    {
      const std::lock_guard lock(mMutex);
      mDrag.reset();
      mPlace.reset();
      mRead = true;
    }
    store.Keep(std::nullopt);
  }

  void PanelPlace::ResetIfAsked(
    PlaceStore& store
  )
  {
    if (gPlaceResetAsked.exchange(false, std::memory_order_acq_rel)) {
      Reset(store);
    }
  }
} // namespace moho::perfpanel
