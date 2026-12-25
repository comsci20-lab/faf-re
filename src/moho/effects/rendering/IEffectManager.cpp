// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/effects/rendering/IEffectManager.h"

#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  scfa::RType* IEffectManager::sType = nullptr;

  /**
   * Initializes one beam create payload with default attachment, geometry,
   * texture, transform, and blend-mode lanes.
   */
  SCreateBeamParams::SCreateBeamParams()
    : mAttachEntity(nullptr)
    , mAttachBoneIndex(-1)
    , mAttachArmyIndex(-1)
    , mStart(0.0f, 0.0f, 0.0f)
    , mEnd(0.0f, 0.0f, 0.0f)
    , mLifetime(1.0f)
    , mWidth(1.0f)
    , mTextureScale(1.0f)
    , mTexture()
    , mSpawnTransform{{1.0f, 1.0f, 1.0f, 0.0f}, moho::math::Vector3<float>(0.0f, 0.0f, 0.0f)}
    , mBlendMode(3)
  {}

  /**
   * Initializes the base interface vtable pointer for effect-manager objects.
   */
  IEffectManager::IEffectManager() = default;

  scfa::RType* IEffectManager::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(IEffectManager));
    }
    return sType;
  }

  IEffectManager::~IEffectManager() = default;

  const CHostedEffectManager* IEffectManager::AsHosted() const noexcept
  {
    return nullptr;
  }
} // namespace moho
