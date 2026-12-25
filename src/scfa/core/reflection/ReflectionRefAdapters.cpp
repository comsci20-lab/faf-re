// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/reflection/ReflectionPrivate.h"
#include "moho/animation/CStorageManipulator.h"
#include "moho/animation/CThrustManipulator.h"
#include "moho/effects/rendering/CEffectManagerImpl.h"
#include "moho/effects/rendering/CEfxEmitter.h"

#include <type_traits>
#include <typeinfo>

namespace
{
  template <class TObject>
  [[nodiscard]] scfa::RRef* BuildNamedPolymorphicRefWithCache(
    scfa::RRef* const out,
    TObject* const object,
    const char* const unqualifiedTypeName,
    const char* const qualifiedTypeName,
    scfa::RType*& declaredTypeCache,
    TypeInfoCache3& cache
  )
  {
    if (!out) {
      return nullptr;
    }

    scfa::RType* declaredRType = declaredTypeCache;
    if (!declaredRType) {
      declaredRType = scfa::REF_FindTypeNamed(unqualifiedTypeName);
      if (!declaredRType && qualifiedTypeName) {
        declaredRType = scfa::REF_FindTypeNamed(qualifiedTypeName);
      }
      declaredTypeCache = declaredRType;
    }

    out->mObj = object;
    out->mType = declaredRType;
    if (!object) {
      return out;
    }

    static_assert(std::is_polymorphic_v<TObject>, "the runtime type comes from the object's vtable");
    const std::type_info* const runtimeTypeInfo = &typeid(*object);

    if (!cache.initialized) {
      cache.initialized = true;
      for (TypeInfoRTypePair& entry : cache.entries) {
        entry.typeInfo = nullptr;
        entry.rType = nullptr;
      }
    }

    int foundSlot = 0;
    while (foundSlot < 3) {
      const TypeInfoRTypePair& entry = cache.entries[foundSlot];
      if (entry.typeInfo == runtimeTypeInfo || (entry.typeInfo && (*entry.typeInfo == *runtimeTypeInfo))) {
        break;
      }
      ++foundSlot;
    }

    scfa::RType* runtimeRType = nullptr;
    if (foundSlot >= 3) {
      runtimeRType = scfa::LookupRType(*runtimeTypeInfo);
      foundSlot = 2;
    } else {
      runtimeRType = cache.entries[foundSlot].rType;
    }

    for (int slot = foundSlot; slot > 0; --slot) {
      cache.entries[slot] = cache.entries[slot - 1];
    }
    cache.entries[0].typeInfo = runtimeTypeInfo;
    cache.entries[0].rType = runtimeRType;

    if (!runtimeRType) {
      return out;
    }

    if (!declaredRType) {
      declaredTypeCache = runtimeRType;
      out->mType = runtimeRType;
      return out;
    }

    if (runtimeRType == declaredRType) {
      return out;
    }

    int32_t baseOffset = 0;
    if (!runtimeRType->IsDerivedFrom(declaredRType, &baseOffset)) {
      scfa::HandleAssertFailure("invariant broken: isDer", 458, kReflectionHeaderPath);
    }

    out->mType = runtimeRType;
    out->mObj = static_cast<void*>(scfa::CompleteObject(object, baseOffset));
    return out;
  }

  template <class TObject>
  [[nodiscard]] scfa::RRef* BuildNamedDeclaredRefWithCache(
    scfa::RRef* const out,
    TObject* const object,
    const char* const unqualifiedTypeName,
    const char* const qualifiedTypeName,
    scfa::RType*& declaredTypeCache
  )
  {
    if (!out) {
      return nullptr;
    }

    scfa::RType* declaredRType = declaredTypeCache;
    if (!declaredRType) {
      declaredRType = scfa::REF_FindTypeNamed(unqualifiedTypeName);
      if (!declaredRType && qualifiedTypeName) {
        declaredRType = scfa::REF_FindTypeNamed(qualifiedTypeName);
      }
      declaredTypeCache = declaredRType;
    }

    out->mObj = object;
    out->mType = declaredRType;
    return out;
  }
  scfa::RType* gCFootPlantManipulatorRRefType = nullptr;
  thread_local TypeInfoCache3 gCFootPlantManipulatorRRefCache{false, {}};
  scfa::RType* gCStorageManipulatorRRefType = nullptr;
  thread_local TypeInfoCache3 gCStorageManipulatorRRefCache{false, {}};
  scfa::RType* gCThrustManipulatorRRefType = nullptr;
  thread_local TypeInfoCache3 gCThrustManipulatorRRefCache{false, {}};
  scfa::RType* gSAssignedLocInfoRRefType = nullptr;
  scfa::RType* gSPickUpInfoRRefType = nullptr;
  scfa::RType* gCEffectManagerImplRRefType = nullptr;
  thread_local TypeInfoCache3 gCEffectManagerImplRRefCache{false, {}};
  scfa::RType* gArmyLaunchInfoRRefType = nullptr;
  scfa::RType* gUnitWeaponInfoRRefType = nullptr;
  scfa::RType* gSOffsetInfoRRefType = nullptr;
  scfa::RType* gCEfxEmitterRRefType = nullptr;
  thread_local TypeInfoCache3 gCEfxEmitterRRefCache{false, {}};
  scfa::RType* gCEfxTrailEmitterRRefType = nullptr;
  thread_local TypeInfoCache3 gCEfxTrailEmitterRRefCache{false, {}};

} // namespace

namespace scfa
{

  RRef RRef_ArchiveToken(
    ArchiveToken* const token
  )
  {
    RRef out{};
    out.mObj = token;

    try {
      out.mType = LookupRType(typeid(ArchiveToken));
    } catch (...) {
      out.mType = nullptr;
    }

    return out;
  }

  /**
   * Builds one temporary `RRef_int` and copies its `(mObj,mType)` pair into
   * caller-owned output storage.
   */
  scfa::RRef* PackRRef_int(
    RRef* const out,
    int* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<int>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_bool` and copies its `(mObj,mType)` pair into
   * caller-owned output storage.
   */
  scfa::RRef* PackRRef_bool(
    RRef* const out,
    bool* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<bool>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_uint` and copies lanes out.
   */
  scfa::RRef* AssignUIntRef(
    RRef* const out,
    unsigned int* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<unsigned int>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_ulong` and copies lanes
   * into caller-provided output storage.
   */
  scfa::RRef* AssignULongRef(
    RRef* const out,
    unsigned long* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<unsigned long>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_ESTITargetType` and copies
   * lanes out.
   */
  scfa::RRef* AssignESTITargetTypeRef(
    RRef* const out,
    moho::ESTITargetType* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::ESTITargetType>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_ESquadClass` and copies
   * lanes out.
   */
  scfa::RRef* AssignESquadClassRef(
    RRef* const out,
    moho::ESquadClass* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::ESquadClass>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_EMauiScrollAxis` and
   * copies lanes out.
   */
  scfa::RRef* AssignEMauiScrollAxisRef(
    RRef* const out,
    moho::EMauiScrollAxis* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::EMauiScrollAxis>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_EMauiEventType` and
   * copies lanes out.
   */
  scfa::RRef* AssignEMauiEventTypeRef(
    RRef* const out,
    moho::EMauiEventType* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::EMauiEventType>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Primary wrapper that materializes a temporary `RRef_EUnitCommandType` and
   * copies lanes out.
   */
  scfa::RRef* AssignEUnitCommandTypeRefPrimary(
    RRef* const out,
    moho::EUnitCommandType* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::EUnitCommandType>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Secondary wrapper that materializes a temporary `RRef_EUnitCommandType` and
   * copies lanes out.
   */
  scfa::RRef* AssignEUnitCommandTypeRefSecondary(
    RRef* const out,
    moho::EUnitCommandType* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::EUnitCommandType>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Materializes one temporary `RRef_EUnitState` and copies `(mObj,mType)` into
   * caller-owned output storage.
   */
  scfa::RRef* PackRRef_EUnitState(
    RRef* const out,
    moho::EUnitState* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::EUnitState>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_EFireState` and copies
   * lanes out.
   */
  scfa::RRef* PackRRef_EFireState(
    RRef* const out,
    moho::EFireState* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::EFireState>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_ESpecialFileType` and
   * copies lanes out.
   */
  scfa::RRef* AssignESpecialFileTypeRefAdapter(
    RRef* const out,
    moho::ESpecialFileType* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::ESpecialFileType>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_EGenericIconType` and
   * copies lanes out.
   */
  scfa::RRef* AssignEGenericIconTypeRef(
    RRef* const out,
    moho::EGenericIconType* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::EGenericIconType>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds a reflection reference for `moho::CFootPlantManipulator` using the
   * manipulator runtime type cache and base-offset normalization.
   */
  scfa::RRef* RRef_CFootPlantManipulator(
    RRef* const out,
    moho::CFootPlantManipulator* const value
  )
  {
    return BuildNamedPolymorphicRefWithCache(
      out,
      value,
      "CFootPlantManipulator",
      "Moho::CFootPlantManipulator",
      gCFootPlantManipulatorRRefType,
      gCFootPlantManipulatorRRefCache
    );
  }

  /**
   * Wrapper lane that materializes one temporary `RRef_CFootPlantManipulator`
   * and copies object/type fields into the destination reference record.
   */
  scfa::RRef* AssignCFootPlantManipulatorRef(
    RRef* const out,
    moho::CFootPlantManipulator* const value
  )
  {
    if (!out) {
      return nullptr;
    }

    RRef tmp{};
    RRef_CFootPlantManipulator(&tmp, value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds a reflection reference for `moho::CStorageManipulator` using the
   * manipulator runtime type cache and base-offset normalization.
   */
  scfa::RRef* RRef_CStorageManipulator(
    RRef* const out,
    moho::CStorageManipulator* const value
  )
  {
    return BuildNamedPolymorphicRefWithCache(
      out,
      value,
      "CStorageManipulator",
      "Moho::CStorageManipulator",
      gCStorageManipulatorRRefType,
      gCStorageManipulatorRRefCache
    );
  }

  /**
   * Builds a reflection reference for `moho::CThrustManipulator` using the
   * manipulator runtime type cache and base-offset normalization.
   */
  scfa::RRef* RRef_CThrustManipulator(
    RRef* const out,
    moho::CThrustManipulator* const value
  )
  {
    return BuildNamedPolymorphicRefWithCache(
      out,
      value,
      "CThrustManipulator",
      "Moho::CThrustManipulator",
      gCThrustManipulatorRRefType,
      gCThrustManipulatorRRefCache
    );
  }

  /**
   * Packs one `RRef_CAcquireTargetTask_P` result into caller-owned output
   * storage.
   */
  scfa::RRef* PackRRef_CAcquireTargetTask_P(
    RRef* const out,
    moho::CAcquireTargetTask** const value
  )
  {
    if (!out) {
      return nullptr;
    }

    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CAcquireTargetTask*>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds a reflection reference for `moho::CEffectManagerImpl` using named
   * declared type lookup, runtime RTTI cache, and base-offset normalization.
   */
  scfa::RRef* RRef_CEffectManagerImpl(
    RRef* const out,
    moho::CEffectManagerImpl* const value
  )
  {
    return BuildNamedPolymorphicRefWithCache(
      out,
      value,
      "CEffectManagerImpl",
      "Moho::CEffectManagerImpl",
      gCEffectManagerImplRRefType,
      gCEffectManagerImplRRefCache
    );
  }

  /**
   * Builds one temporary `RRef_CEffectManagerImpl` and copies its
   * `(mObj,mType)` pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CEffectManagerImpl(
    RRef* const out,
    moho::CEffectManagerImpl* const value
  )
  {
    RRef tmp{};
    (void)RRef_CEffectManagerImpl(&tmp, value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_IEffect` and copies its `(mObj,mType)` pair into
   * caller-owned output storage.
   */
  scfa::RRef* PackRRef_IEffect(
    RRef* const out,
    moho::IEffect* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::IEffect>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_CEfxBeam` and copies its `(mObj,mType)` pair
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CEfxBeam(
    RRef* const out,
    moho::CEfxBeam* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CEfxBeam>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_CountedPtr_CParticleTexture` and copies its
   * `(mObj,mType)` pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CountedPtr_CParticleTexture(
    RRef* const out,
    moho::CountedPtr<moho::CParticleTexture>* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CountedPtr<moho::CParticleTexture>>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_SEfxCurve` and copies its `(mObj,mType)` pair
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_SEfxCurve(
    RRef* const out,
    moho::SEfxCurve* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::SEfxCurve>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds a reflection reference for `moho::CEfxEmitter` using named declared
   * type lookup, runtime RTTI cache, and base-offset normalization.
   */
  scfa::RRef* RRef_CEfxEmitter(
    RRef* const out,
    moho::CEfxEmitter* const value
  )
  {
    return BuildNamedPolymorphicRefWithCache(
      out, value, "CEfxEmitter", "Moho::CEfxEmitter", gCEfxEmitterRRefType, gCEfxEmitterRRefCache
    );
  }

  /**
   * Builds one temporary `RRef_CEfxEmitter` and copies its `(mObj,mType)` pair
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CEfxEmitter(
    RRef* const out,
    moho::CEfxEmitter* const value
  )
  {
    RRef tmp{};
    (void)RRef_CEfxEmitter(&tmp, value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds a reflection reference for `moho::CEfxTrailEmitter` using named
   * declared type lookup, runtime RTTI cache, and base-offset normalization.
   */
  scfa::RRef* RRef_CEfxTrailEmitter(
    RRef* const out,
    moho::CEfxTrailEmitter* const value
  )
  {
    return BuildNamedPolymorphicRefWithCache(
      out, value, "CEfxTrailEmitter", "Moho::CEfxTrailEmitter", gCEfxTrailEmitterRRefType, gCEfxTrailEmitterRRefCache
    );
  }

  /**
   * Builds one temporary `RRef_CEfxTrailEmitter` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CEfxTrailEmitter(
    RRef* const out,
    moho::CEfxTrailEmitter* const value
  )
  {
    RRef tmp{};
    (void)RRef_CEfxTrailEmitter(&tmp, value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_IEffect_P` and copies its `(mObj,mType)` pair
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_IEffect_P(
    RRef* const out,
    moho::IEffect** const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::IEffect*>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Materializes a temporary `RRef_CollisionBeamEntity` and copies the resulting
   * object/type lanes into the destination reference.
   */
  scfa::RRef* AssignCollisionBeamEntityRef(
    RRef* const out,
    moho::CollisionBeamEntity* const value
  )
  {
    if (!out) {
      return nullptr;
    }

    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CollisionBeamEntity>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one temporary `RRef_Prop` and copies `(mObj,mType)` into caller-owned
   * output storage.
   */
  scfa::RRef* PackRRef_Prop(
    RRef* const out,
    moho::Prop* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::Prop>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_Entity_P` and copies its `(mObj,mType)` pair
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_Entity_P(
    RRef* const out,
    moho::Entity** const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::Entity*>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Materializes one temporary `RRef_WeakPtr_Entity` and copies `(mObj,mType)`
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_WeakPtr_Entity(
    RRef* const out,
    moho::WeakPtr<moho::Entity>* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::WeakPtr<moho::Entity>>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_EntityDB` and copies lanes
   * out.
   */
  scfa::RRef* AssignEntityDBRef(
    RRef* const out,
    moho::EntityDB* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::EntityDB>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_SPhysConstants` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_SPhysConstantsA(
    RRef* const out,
    moho::SPhysConstants* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::SPhysConstants>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Secondary pack lane that builds one temporary `RRef_SPhysConstants` and
   * copies its `(mObj,mType)` pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_SPhysConstantsB(
    RRef* const out,
    moho::SPhysConstants* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::SPhysConstants>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_SPhysBody` and copies lanes
   * out.
   */
  scfa::RRef* AssignSPhysBodyRef(
    RRef* const out,
    moho::SPhysBody* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::SPhysBody>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Materializes one temporary `RRef_Unit` and copies `(mObj,mType)` into
   * caller-owned output storage.
   */
  scfa::RRef* PackRRef_Unit(
    RRef* const out,
    moho::Unit* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::Unit>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_IUnit` and copies its `(mObj,mType)` pair into
   * caller-owned output storage.
   */
  scfa::RRef* PackRRef_IUnit(
    RRef* const out,
    moho::IUnit* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::IUnit>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_WeakPtr_IUnit` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_WeakPtr_IUnit(
    RRef* const out,
    moho::WeakPtr<moho::IUnit>* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::WeakPtr<moho::IUnit>>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_PathQueue` and copies its `(mObj,mType)` pair
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_PathQueue(
    RRef* const out,
    moho::PathQueue* const value
  )
  {
    if (out == nullptr) {
      return nullptr;
    }

    RRef tmp{};
    tmp = scfa::MakeRRef<moho::PathQueue>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_RBlueprint` and copies its `(mObj,mType)` pair
   * into caller-provided storage.
   */
  scfa::RRef* PackRRef_RBlueprint(
    RRef* const out,
    moho::RBlueprint* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::RBlueprint>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin adapter lane that forwards `{out,value}` into `RRef_RRuleGameRules`.
   */
  scfa::RRef* AssignRRuleGameRulesRef(
    RRef* const out,
    moho::RRuleGameRules* const value
  )
  {
    *out = scfa::MakeRRef<moho::RRuleGameRules>(value);
    return out;
  }

  /**
   * Materializes one temporary `RRef_SRuleFootprintsBlueprint` and copies
   * object/type lanes into `out`.
   */
  scfa::RRef* AssignSRuleFootprintsBlueprintRef(
    RRef* const out,
    moho::SRuleFootprintsBlueprint* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::SRuleFootprintsBlueprint>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_ResourceDeposit` and copies its `(mObj,mType)`
   * pair into caller-provided storage.
   */
  scfa::RRef* PackRRef_ResourceDeposit(
    RRef* const out,
    moho::ResourceDeposit* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::ResourceDeposit>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_REmitterBlueprint` and copies its `(mObj,mType)`
   * pair into caller-provided storage.
   */
  scfa::RRef* PackRRef_REmitterBlueprint(
    RRef* const out,
    moho::REmitterBlueprint* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::REmitterBlueprint>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_RBeamBlueprint` and copies its `(mObj,mType)`
   * pair into caller-provided storage.
   */
  scfa::RRef* PackRRef_RBeamBlueprint(
    RRef* const out,
    moho::RBeamBlueprint* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::RBeamBlueprint>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_RTrailBlueprint` and copies its `(mObj,mType)`
   * pair into caller-provided storage.
   */
  scfa::RRef* PackRRef_RTrailBlueprint(
    RRef* const out,
    moho::RTrailBlueprint* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::RTrailBlueprint>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Materializes one temporary `RRef_EntityCategory` and copies object/type
   * lanes into `out`.
   */
  scfa::RRef* AssignEntityCategoryRef(
    RRef* const out,
    moho::EntityCategorySet* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::EntityCategorySet>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_COGrid` and copies lanes
   * out.
   */
  scfa::RRef* AssignCOGridRef(
    RRef* const out,
    moho::COGrid* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::COGrid>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one temporary `RRef_CArmyImpl` and copies `(mObj,mType)` into
   * caller-owned output storage.
   */
  scfa::RRef* PackRRef_CArmyImpl(
    RRef* const out,
    moho::CArmyImpl* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CArmyImpl>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one temporary `RRef_SimArmy_P` result into caller-owned output
   * storage by copying the `(mObj,mType)` lane pair.
   */
  scfa::RRef* PackRRef_SimArmy_P(
    RRef* const out,
    moho::SimArmy** const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::SimArmy*>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one temporary `RRef_SimArmy` result into caller-owned output storage
   * by copying the `(mObj,mType)` lane pair.
   */
  scfa::RRef* PackRRef_SimArmy(
    RRef* const out,
    moho::SimArmy* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::SimArmy>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_LaunchInfoNew` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_LaunchInfoNew(
    RRef* const out,
    moho::LaunchInfoNew* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::LaunchInfoNew>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds a reflection reference for `moho::ArmyLaunchInfo` via declared type
   * name lookup.
   */
  scfa::RRef* RRef_ArmyLaunchInfo(
    RRef* const out,
    moho::ArmyLaunchInfo* const value
  )
  {
    return BuildNamedDeclaredRefWithCache(
      out, value, "ArmyLaunchInfo", "Moho::ArmyLaunchInfo", gArmyLaunchInfoRRefType
    );
  }

  /**
   * Builds one temporary `RRef_ArmyLaunchInfo` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_ArmyLaunchInfo(
    RRef* const out,
    moho::ArmyLaunchInfo* const value
  )
  {
    RRef tmp{};
    (void)RRef_ArmyLaunchInfo(&tmp, value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_CSimResources` and copies its `(mObj,mType)`
   * pair into caller-provided storage.
   */
  scfa::RRef* PackRRef_CSimResources(
    RRef* const out,
    moho::CSimResources* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CSimResources>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_CAiBrain` and copies its `(mObj,mType)` pair
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CAiBrain(
    RRef* const out,
    moho::CAiBrain* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CAiBrain>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds a reflection reference for `moho::SAssignedLocInfo` via declared type
   * name lookup.
   */
  scfa::RRef* RRef_SAssignedLocInfo(
    RRef* const out,
    moho::SAssignedLocInfo* const value
  )
  {
    return BuildNamedDeclaredRefWithCache(
      out, value, "SAssignedLocInfo", "Moho::SAssignedLocInfo", gSAssignedLocInfoRRefType
    );
  }

  /**
   * Builds one temporary `RRef_SAssignedLocInfo` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_SAssignedLocInfo(
    RRef* const out,
    moho::SAssignedLocInfo* const value
  )
  {
    RRef tmp{};
    (void)RRef_SAssignedLocInfo(&tmp, value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds a reflection reference for `moho::SPickUpInfo` via declared type
   * name lookup.
   */
  scfa::RRef* RRef_SPickUpInfo(
    RRef* const out,
    moho::SPickUpInfo* const value
  )
  {
    return BuildNamedDeclaredRefWithCache(out, value, "SPickUpInfo", "Moho::SPickUpInfo", gSPickUpInfoRRefType);
  }

  /**
   * Packs one temporary `RRef_CUnitCommand` result into caller-owned output
   * storage.
   */
  scfa::RRef* PackRRef_CUnitCommand(
    RRef* const out,
    moho::CUnitCommand* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CUnitCommand>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one temporary `RRef_CUnitCommand_P` result into caller-owned output
   * storage.
   */
  scfa::RRef* PackRRef_CUnitCommand_P(
    RRef* const out,
    moho::CUnitCommand** const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CUnitCommand*>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one `RRef_WeakPtr_CUnitCommand` result into caller-owned output
   * storage.
   */
  scfa::RRef* PackRRef_WeakPtr_CUnitCommand(
    RRef* const out,
    moho::WeakPtr<moho::CUnitCommand>* const value
  )
  {
    if (!out) {
      return nullptr;
    }

    RRef tmp{};
    tmp = scfa::MakeRRef<moho::WeakPtr<moho::CUnitCommand>>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one temporary `RRef_CUnitCommandQueue` and copies `(mObj,mType)` into
   * caller-owned output storage.
   */
  scfa::RRef* PackRRef_CUnitCommandQueue(
    RRef* const out,
    moho::CUnitCommandQueue* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CUnitCommandQueue>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one `RRef_UnitWeapon` result into caller-owned output storage.
   */
  scfa::RRef* PackRRef_UnitWeapon(
    RRef* const out,
    moho::UnitWeapon* const value
  )
  {
    if (!out) {
      return nullptr;
    }

    RRef tmp{};
    tmp = scfa::MakeRRef<moho::UnitWeapon>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds a reflection reference for `moho::UnitWeaponInfo` via declared type
   * name lookup.
   */
  scfa::RRef* RRef_UnitWeaponInfo(
    RRef* const out,
    moho::UnitWeaponInfo* const value
  )
  {
    return BuildNamedDeclaredRefWithCache(
      out, value, "UnitWeaponInfo", "Moho::UnitWeaponInfo", gUnitWeaponInfoRRefType
    );
  }

  /**
   * Packs one `RRef_UnitWeapon_P` result into caller-owned output storage.
   */
  scfa::RRef* PackRRef_UnitWeapon_P(
    RRef* const out,
    moho::UnitWeapon** const value
  )
  {
    if (!out) {
      return nullptr;
    }

    RRef tmp{};
    tmp = scfa::MakeRRef<moho::UnitWeapon*>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_IdPool` and copies lanes out.
   */
  scfa::RRef* AssignIdPoolRef(
    RRef* const out,
    moho::IdPool* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::IdPool>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds a reflection reference for `moho::SOffsetInfo` via declared type
   * name lookup.
   */
  scfa::RRef* RRef_SOffsetInfo(
    RRef* const out,
    moho::SOffsetInfo* const value
  )
  {
    return BuildNamedDeclaredRefWithCache(out, value, "SOffsetInfo", "Moho::SOffsetInfo", gSOffsetInfoRRefType);
  }

  /**
   * Builds one temporary `RRef_SOffsetInfo` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_SOffsetInfo(
    RRef* const out,
    moho::SOffsetInfo* const value
  )
  {
    RRef tmp{};
    (void)RRef_SOffsetInfo(&tmp, value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_HPathCell` and copies
   * lanes out.
   */
  scfa::RRef* AssignHPathCellRef(
    RRef* const out,
    moho::HPathCell* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::HPathCell>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_CArmyStatItem_P` and
   * copies lanes out.
   */
  scfa::RRef* AssignCArmyStatItemPointerRef(
    RRef* const out,
    moho::CArmyStatItem** const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CArmyStatItem*>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Materializes one temporary `RRef_CEconomyEvent_P` and copies `(mObj,mType)`
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CEconomyEvent_P(
    RRef* const out,
    moho::CEconomyEvent** const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CEconomyEvent*>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_CEconomyEvent` and copies
   * lanes out.
   */
  scfa::RRef* AssignCEconomyEventRef(
    RRef* const out,
    moho::CEconomyEvent* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CEconomyEvent>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one `RRef_CDecalBuffer` result into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CDecalBuffer(
    RRef* const out,
    moho::CDecalBuffer* const value
  )
  {
    if (out == nullptr) {
      return nullptr;
    }

    RRef temporary{};
    temporary = scfa::MakeRRef<moho::CDecalBuffer>(value);
    out->mObj = temporary.mObj;
    out->mType = temporary.mType;
    return out;
  }

  /**
   * Packs one `RRef_CDecalHandle_P` result into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CDecalHandle_P(
    RRef* const out,
    moho::CDecalHandle** const value
  )
  {
    if (out == nullptr) {
      return nullptr;
    }

    RRef temporary{};
    temporary = scfa::MakeRRef<moho::CDecalHandle*>(value);
    out->mObj = temporary.mObj;
    out->mType = temporary.mType;
    return out;
  }

  /**
   * Packs one `RRef_CDecalHandle` result into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CDecalHandle(
    RRef* const out,
    moho::CDecalHandle* const value
  )
  {
    if (out == nullptr) {
      return nullptr;
    }

    RRef temporary{};
    temporary = scfa::MakeRRef<moho::CDecalHandle>(value);
    out->mObj = temporary.mObj;
    out->mType = temporary.mType;
    return out;
  }

  /**
   * Packs one `RRef_CAiAttackerImpl` result into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CAiAttackerImpl(
    RRef* const out,
    moho::CAiAttackerImpl* const value
  )
  {
    if (!out) {
      return nullptr;
    }

    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CAiAttackerImpl>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_CAiTransportImpl` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CAiTransportImpl(
    RRef* const out,
    moho::CAiTransportImpl* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CAiTransportImpl>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one `RRef_CAiSteeringImpl` result into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CAiSteeringImpl(
    RRef* const out,
    moho::CAiSteeringImpl* const value
  )
  {
    if (!out) {
      return nullptr;
    }

    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CAiSteeringImpl>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one `RRef_CAiSiloBuildImpl` result into caller-owned output storage.
   */
  scfa::RRef* PackRRef_CAiSiloBuildImpl(
    RRef* const out,
    moho::CAiSiloBuildImpl* const value
  )
  {
    if (!out) {
      return nullptr;
    }

    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CAiSiloBuildImpl>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_SAiReservedTransportBone` and copies its
   * `(mObj,mType)` pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_SAiReservedTransportBone(
    RRef* const out,
    moho::SAiReservedTransportBone* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::SAiReservedTransportBone>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_SAttachPoint` and copies its `(mObj,mType)` pair
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_SAttachPoint(
    RRef* const out,
    moho::SAttachPoint* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::SAttachPoint>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_SPointVector` and copies its `(mObj,mType)` pair
   * into caller-owned output storage.
   */
  scfa::RRef* PackRRef_SPointVector(
    RRef* const out,
    moho::SPointVector* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::SPointVector>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one temporary `RRef_Shield` result into caller-owned output storage
   * by copying the `(mObj,mType)` lane pair.
   */
  scfa::RRef* PackRRef_Shield(
    RRef* const out,
    moho::Shield* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::Shield>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Packs one temporary `RRef_Shield_P` result into caller-owned output
   * storage by copying the `(mObj,mType)` lane pair.
   */
  scfa::RRef* PackRRef_Shield_P(
    RRef* const out,
    moho::Shield** const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::Shield*>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_PositionHistory` and
   * copies lanes out.
   */
  scfa::RRef* AssignPositionHistoryRef(
    RRef* const out,
    moho::PositionHistory* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::PositionHistory>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_RDebugNavPath` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_RDebugNavPath(
    RRef* const out,
    moho::RDebugNavPath* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::RDebugNavPath>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_RDebugNavWaypoints` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_RDebugNavWaypoints(
    RRef* const out,
    moho::RDebugNavWaypoints* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::RDebugNavWaypoints>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_RDebugNavSteering` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_RDebugNavSteering(
    RRef* const out,
    moho::RDebugNavSteering* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::RDebugNavSteering>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Builds one temporary `RRef_RDebugWeapons` and copies its `(mObj,mType)`
   * pair into caller-owned output storage.
   */
  scfa::RRef* PackRRef_RDebugWeapons(
    RRef* const out,
    moho::RDebugWeapons* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::RDebugWeapons>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_CIntel` and copies lanes
   * out.
   */
  scfa::RRef* AssignCIntelRef(
    RRef* const out,
    moho::CIntel* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CIntel>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_CIntelPosHandle` and
   * copies lanes out.
   */
  scfa::RRef* AssignCIntelPosHandleRef(
    RRef* const out,
    moho::CIntelPosHandle* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CIntelPosHandle>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Materializes one temporary `RRef_CUnitMotion` and copies `(mObj,mType)` into
   * caller-owned output storage.
   */
  scfa::RRef* PackRRef_CUnitMotion(
    RRef* const out,
    moho::CUnitMotion* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CUnitMotion>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_CRandomStream` and copies lanes out.
   */
  scfa::RRef* AssignCRandomStreamRef(
    RRef* const out,
    moho::CRandomStream* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CRandomStream>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_CPlatoon` and copies lanes
   * out.
   */
  scfa::RRef* AssignCPlatoonRef(
    RRef* const out,
    moho::CPlatoon* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<moho::CPlatoon>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

  /**
   * Thin wrapper that materializes a temporary `RRef_Table` and copies lanes
   * out.
   */
  scfa::RRef* AssignTableRef(
    RRef* const out,
    Table* const value
  )
  {
    RRef tmp{};
    tmp = scfa::MakeRRef<Table>(value);
    out->mObj = tmp.mObj;
    out->mType = tmp.mType;
    return out;
  }

} // namespace scfa
