// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string>

// Added in our engine implementation: a render resolution that follows the frame rate (`ren_RenderScaleFps`). The
// temporal resolve and the upscale already bring a world drawn at a share of the view to its full size (TemporalAA.h
// and RenderScale.h, `ren_RenderScale`); with a frame rate to hold, that share is chosen each frame between 0.5 and
// the player's own setting, from the last frames' length and from how long the frame thread waited for the card
// (scfa/gal/backends/common/ DynamicResolution.h holds the rule and its tests).
namespace moho
{
  // ren_RenderScaleFps: the frame rate the share is chosen to hold; 0 leaves the share the player's own. -1 (the
  // default on Android; 0 elsewhere): the frame rate limit while ren_RenderScale is Automatic, else as 0.
  // /renderscalefps N on the command line.
  extern float ren_RenderScaleFps;
  // ren_RenderScaleFpsFloor: the smallest share it may choose (0.5 to 1). Default 0.5.
  extern float ren_RenderScaleFpsFloor;

  // The share the next frame draws the world at, given the player's own share (`ceiling`). Called by the view the
  // temporal resolve rebuilds, or for the scaled world of a head; `ceiling` itself while no frame rate is set. The
  // first display that asks in a frame decides how far below its ceiling the picture goes, the others go as far below
  // theirs.
  [[nodiscard]] float REN_DynamicRenderScale(float ceiling);
  /// The share the world was last drawn at, for what tells the player of it.
  [[nodiscard]] float REN_RenderShareInUse() noexcept;

  // The shares chosen since the last call, for the log's pace line; empty when no frame rate was held.
  [[nodiscard]] std::string REN_DynamicRenderScaleReport();
} // namespace moho
