// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

namespace moho::lighting
{
  /**
   * Added in our engine implementation (`ren_ModernLighting`, docs/MODERN_LIGHTING.md): 1 builds mesh.fx and terrain.fx
   * with the modern lighting patch (ModernLightingPatch.h), 0 (the default) keeps FAF's lighting. Direct3D 11, 12 and
   * Vulkan; switching rebuilds both effects.
   */
  extern int ren_ModernLighting;

  /** Whether mesh.fx and terrain.fx should be built with the patch now (the switch, on a backend that takes it). */
  bool ModernLightingWanted();

  /** `effect` ("mesh" or "terrain") was built while the switch was `wanted`. */
  void SetModernLightingBuilt(const char* effect, bool wanted);

  /** Rebuilds mesh.fx and terrain.fx when the switch no longer matches what they were built with; true when it did. */
  bool ApplyModernLightingLive();

  /** Sets this frame's strengths on both effects (call after the HDR frame is begun, before anything is lit). */
  void BindModernLightingFrame();
} // namespace moho::lighting
