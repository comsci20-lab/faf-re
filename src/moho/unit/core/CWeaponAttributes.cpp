// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/CWeaponAttributes.h"

#include <limits>

#include "moho/resource/blueprints/RUnitBlueprint.h"

namespace moho
{
  CWeaponAttributes::CWeaponAttributes(
    RUnitBlueprintWeapon* const blueprint
  )
    : mBlueprint(blueprint)
    , mFiringTolerance(-1.0f)
    , mRateOfFire(-1.0f)
    , mMinRadius(-1.0f)
    , mMaxRadius(-1.0f)
    , mMinRadiusSq(-1.0f)
    , mMaxRadiusSq(-1.0f)
    , mMaxHeightDiff(scfa::pInf)
    , mType()
    , mDamageRadius(-1.0f)
    , mDamage(-1.0f)
    , mUnusedSaveFloat0(-1.0f)
    , mUnusedSaveFloat1(-1.0f)
  {
    if (mBlueprint) {
      mMinRadiusSq = mBlueprint->MinRadius * mBlueprint->MinRadius;
      mMaxRadiusSq = mBlueprint->MaxRadius * mBlueprint->MaxRadius;
    }
  }

  void CWeaponAttributes::SetType(
    fa::string type
  )
  {
    mType.assign(type, 0u, fa::string::npos);
  }

  float CWeaponAttributes::GetDamage() const
  {
    if (mDamage < 0.0f && mBlueprint != nullptr) {
      return mBlueprint->Damage;
    }
    return mDamage;
  }

  /**
   * Returns `mType` when non-empty; otherwise returns `mBlueprint->mDamageType`.
   */
  fa::string CWeaponAttributes::GetName() const
  {
    const fa::string* sourceName = &mType;
    if (mType.empty()) {
      sourceName = &mBlueprint->DamageType;
    }

    fa::string result;
    result.assign(*sourceName, 0u, fa::string::npos);
    return result;
  }
} // namespace moho
