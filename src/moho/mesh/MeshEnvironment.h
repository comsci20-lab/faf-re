// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstring>

#include "legacy/containers/String.h"
#include "moho/math/Vector3.h"

namespace moho
{
  class MeshEnvironment
  {
  public:
    /**
     * Initializes default cube-map path and fallback mesh-lighting shader parameters.
     */
    MeshEnvironment();

    /**
     * Resets cube-map path storage to an empty SSO string state.
     */
    virtual ~MeshEnvironment();

    /**
     * Clears and frees cube-map path storage while keeping the object alive.
     */
    void ResetCubeMapPathStorage();

  public:
    fa::string mCubeMapPath;
    float mFallbackLightMultiplier;
    moho::math::Vector3f mFallbackSunDiffuseColor;
    moho::math::Vector3f mFallbackSunAmbientColor;
    moho::math::Vector3f mFallbackShadowFillColor;
    float mFallbackSunDirectionAngle0Radians; // constructor-seeded, used by external update paths
    float mFallbackSunDirectionAngle1Radians; // constructor-seeded, used by external update paths
    moho::math::Vector3f mFallbackSunDirection;
  };
} // namespace moho
