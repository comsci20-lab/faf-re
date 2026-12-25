// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "moho/particles/CParticleTextureCountedPtr.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
  class RType;
} // namespace scfa

namespace moho
{
  struct SWorldParticle
  {
    enum class BlendMode : std::int32_t
    {
      Mode0 = 0,
      Mode1 = 1,
      Mode2 = 2,
      Mode3 = 3,
    };

    enum class ZMode : std::int32_t
    {
      Mode0 = 0,
      Mode1 = 1,
      Mode2 = 2,
      Mode3 = 3,
    };

    inline static scfa::RType* sType = nullptr;
    inline static scfa::RType* sBlendModeType = nullptr;
    inline static scfa::RType* sZModeType = nullptr;

    /**
     * Initializes one world-particle payload with default resistance, size,
     * blend/z modes, texture lanes, and army-index sentinel.
     */
    SWorldParticle();

    /**
     * Air drag, from `REmitterBlueprint::ParticleResistance`. Not an "is this
     * particle alive" flag: `CEfxEmitter::UpdateCurve` fills it from the
     * blueprint's resistance switch, the render bucket keys on it, and
     * `SParticleRenderBucket::SelectTechnique` publishes it to the
     * particle shader's drag-enabled variable.
     */
    bool mDragEnabled = false;
    float mResistance = 0.0f;
    moho::math::Vector3<float> mPos;
    moho::math::Vector3<float> mDir;
    moho::math::Vector3<float> mAccel;
    float mInterop = 0.0f;
    float mLifetime = 0.0f;
    float mFramerate = 0.0f;
    float mValue1 = 0.0f;
    float mTextureSelection = 0.0f;
    float mValue3 = 0.0f;
    float mRampSelection = 0.0f;
    float mBeginSize = 0.0f;
    float mEndSize = 0.0f;
    float mAngle = 0.0f;
    float mRotationCurve = 0.0f;
    float mSortOrder = 0.0f;
    CountedPtr_CParticleTexture mTexture;
    CountedPtr_CParticleTexture mRampTexture;
    fa::string mTypeTag;
    std::int32_t mArmyIndex = 0;
    BlendMode mBlendMode = BlendMode::Mode0;
    ZMode mZMode = ZMode::Mode0;

    /**
     * Loads one world-particle payload from archive in the original field order.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves one world-particle payload to archive in the original field order.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };
} // namespace moho
