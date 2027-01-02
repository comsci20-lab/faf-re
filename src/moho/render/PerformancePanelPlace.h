// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the place that the player gives the performance panel, its drag, and the console
// command ren_PerformancePanelReset. PerformancePanel.cpp says where the mouse is and keeps the place in the
// preferences.

#include "moho/render/PerformancePlace.h"

#include <mutex>
#include <optional>

namespace moho::perfpanel
{
  /**
   * Where the place outlives the game.
   */
  class PlaceStore
  {
  public:
    virtual ~PlaceStore() = default;
    [[nodiscard]] virtual std::optional<Place> Read() = 0;
    /**
     * Nothing: the store forgets the place. It may take as long as a file takes, so no lock of the panel is held.
     */
    virtual void Keep(std::optional<Place> place) = 0;
  };

  /**
   * All of it is for the window's thread and the one that draws. Every other thread asks by gPlaceResetAsked
   * (PerformanceHooks.h), which waits for nothing (issue #1496).
   */
  class PanelPlace
  {
  public:
    /**
     * Where the player has put the panel; nothing: it finds its place itself. The first call reads the store.
     */
    [[nodiscard]] std::optional<Place> Get(PlaceStore& store);

    /**
     * The mouse takes the panel by its handle at (`x`, `y`).
     */
    void Take(float x, float y, Corner corner);
    void Move(float x, float y, Size panel, Size screen);
    /**
     * The mouse holds the panel no more; a place that it has dragged the panel to is kept.
     */
    void LetGo(PlaceStore& store);

    /**
     * Back to the place that the panel finds itself, also after a restart.
     */
    void Reset(PlaceStore& store);
    /**
     * Resets when somebody has asked since the last call.
     */
    void ResetIfAsked(PlaceStore& store);

  private:
    std::mutex mMutex;
    std::optional<Drag> mDrag;
    std::optional<Place> mPlace;
    bool mRead = false; // mPlace is what the store says, or newer
  };
} // namespace moho::perfpanel
