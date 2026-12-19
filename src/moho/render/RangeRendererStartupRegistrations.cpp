// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/render/RangeRendererStartupRegistrations.h"

#include "moho/console/CConCommand.h"

namespace moho
{
  // The four range flags start zeroed: every range-ring pass is off until the
  // console or a profile turns it on. `ren_Ranges` starts on, and both
  // thickness coefficients start at 0.0009765625f (1/1024).
  bool range_RenderSelected = false;
  bool range_RenderHighlighted = false;
  bool range_RenderBuild = false;
  bool range_Fill = false;
  float range_InnerThicknessCoeff = 0.0009765625f;
  float range_OuterThicknessCoeff = 0.0009765625f;
  bool ren_Ranges = true;

  // Additive, defaults off.
  bool range_RenderSelectedAtCursor = false;

  // Additive, defaults off.
  bool range_RenderReclaimAtCursor = false;

  // Additive, defaults off.
  bool range_RenderHoveredAttack = false;

  bool range_StencilFlush = true;

  bool range_ViewCull = true;
} // namespace moho

namespace
{
  // Every description pointer in this family resolves to the empty string in
  // the image.
  constexpr const char* kRangeConVarNoDescription = "";

  moho::TConVar<bool>
    gTConVar_range_RenderSelected("range_RenderSelected", kRangeConVarNoDescription, &moho::range_RenderSelected);

  moho::TConVar<bool> gTConVar_range_RenderHighlighted(
    "range_RenderHighlighted",
    kRangeConVarNoDescription,
    &moho::range_RenderHighlighted
  );

  moho::TConVar<bool>
    gTConVar_range_RenderBuild("range_RenderBuild", kRangeConVarNoDescription, &moho::range_RenderBuild);

  /**
   * Registered the same way as the family so a mod can drive it with
   * `ConExecute`.
   */
  moho::TConVar<bool> gTConVar_range_RenderSelectedAtCursor(
    "range_RenderSelectedAtCursor",
    kRangeConVarNoDescription,
    &moho::range_RenderSelectedAtCursor
  );

  /**
   * Registered the same way as the family so a mod can drive it with
   * `ConExecute`.
   */
  moho::TConVar<bool> gTConVar_range_RenderReclaimAtCursor(
    "range_RenderReclaimAtCursor",
    kRangeConVarNoDescription,
    &moho::range_RenderReclaimAtCursor
  );

  /**
   * Registered the same way as the family so a mod can drive it with
   * `ConExecute`.
   */
  moho::TConVar<bool> gTConVar_range_RenderHoveredAttack(
    "range_RenderHoveredAttack",
    kRangeConVarNoDescription,
    &moho::range_RenderHoveredAttack
  );

  moho::TConVar<bool> gTConVar_range_StencilFlush(
    "range_StencilFlush",
    "Draw range rings 127 at a time with a stencil flush after each batch (1, the default), so 128 or more "
    "overlapping rings merge cleanly. 0 keeps the original 1000-ring batches, which leave ring outlines inside "
    "dense clusters and gaps in their outer outline.",
    &moho::range_StencilFlush
  );

  moho::TConVar<bool> gTConVar_range_ViewCull(
    "range_ViewCull",
    "Skip range-ring volumes that cannot change the image: those out of view, and those that only reach parts of "
    "the view another ring's fill already covers (1, the default). 0 draws every volume.",
    &moho::range_ViewCull
  );

  moho::TConVar<bool> gTConVar_range_Fill("range_Fill", kRangeConVarNoDescription, &moho::range_Fill);

  moho::TConVar<float> gTConVar_range_InnerThicknessCoeff(
    "range_InnerThicknessCoeff",
    kRangeConVarNoDescription,
    &moho::range_InnerThicknessCoeff
  );

  moho::TConVar<float> gTConVar_range_OuterThicknessCoeff(
    "range_OuterThicknessCoeff",
    kRangeConVarNoDescription,
    &moho::range_OuterThicknessCoeff
  );

  moho::TConVar<bool> gTConVar_ren_Ranges("ren_Ranges", kRangeConVarNoDescription, &moho::ren_Ranges);
} // namespace
