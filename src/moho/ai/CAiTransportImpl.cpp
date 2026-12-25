// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/CAiTransportImpl.h"
#include "legacy/math/X87Math.h"
#include "legacy/algorithms/Sort.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/utils/Logging.h"
#include "moho/ai/CAiFormationDBImpl.h"
#include "moho/ai/CAiFormationInstance.h"
#include "moho/ai/IAiFormationDB.h"
#include "moho/ai/IAiNavigator.h"
#include "moho/animation/CAniActor.h"
#include "moho/animation/CAniSkel.h"
#include "moho/containers/SCoordsVec2.h"
#include "moho/entity/EntityDb.h"
#include "moho/entity/EntityCategoryLookupResolver.h"
#include "moho/entity/SEntAttachInfo.h"
#include "moho/lua/SCR_ToLua.h"
#include "moho/math/MathReflection.h"
#include "moho/math/QuaternionMath.h"
#include "moho/math/Vector3f.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "moho/sim/CMersenneTwister.h"
#include "moho/sim/CRandomStream.h"
#include "moho/sim/RRuleGameRules.h"
#include "moho/sim/SOCellPos.h"
#include "moho/sim/SFootprint.h"
#include "moho/sim/Sim.h"
#include "scfa/core/reflection/Reflection.h"

using namespace moho;

/**
 * Initializes fallback position/orientation lanes and resets pickup-unit set
 * storage to an empty inline-backed state.
 */
STransportPickUpInfo::STransportPickUpInfo()
  : mFallbackPos{0.0f, 0.0f}
  , mOri(0.0f, 0.0f, 0.0f, 0.0f)
  , mPos(0.0f, 0.0f, 0.0f)
  , mUnits()
  , mHasSpace(0)
{
  mUnits.ListResetLinks();
  mUnits.Clear();
}

/**
 * Linear-scans the pickup set's contiguous storage, converting each entry to its owning unit, and reports whether
 * `unit` is among them.
 */
bool STransportPickUpInfo::HasUnit(
  const Unit* const unit
) const noexcept
{
  for (const Unit* const entry : mUnits) {
    if (entry == unit) {
      return true;
    }
  }

  return false;
}

/**
 * Finds the first pickup-entry matching `unit`, removes that slot from the
 * contiguous vector storage, and clears `mHasSpace` when the set is empty.
 */
void STransportPickUpInfo::RemoveUnit(
  Unit* const unit
) noexcept
{
  Entity** const begin = mUnits.mVec.begin();
  Entity** const end = mUnits.mVec.end();
  for (Entity** it = begin; it != end; ++it) {
    if (static_cast<Unit*>(*it) == unit) {
      (void)mUnits.mVec.erase(it);
      break;
    }
  }

  if (mUnits.mVec.begin() == mUnits.mVec.end()) {
    mHasSpace = 0u;
  }
}

/**
 * Reads the fallback position (SCoordsVec2), orientation (Quaternionf), world position (Vector3f), unit set
 * (EntitySetTemplate<Unit>), and has-space flag from the archive via cached RType lookups.
 */
void STransportPickUpInfo::MemberDeserialize(
  scfa::ReadArchive* const archive
)
{
  if (!archive) {
    return;
  }

  static scfa::RType* const coordsType = scfa::LookupRType(typeid(SCoordsVec2));
  static scfa::RType* const quatType = scfa::LookupRType(typeid(moho::math::Quaternion<float>));
  static scfa::RType* const vecType = scfa::LookupRType(typeid(moho::math::Vector3<float>));
  static scfa::RType* const unitsType = scfa::LookupRType(typeid(EntitySetTemplate<Unit>));

  const scfa::RRef ownerRef{};
  archive->Read(coordsType, &mFallbackPos, ownerRef);
  archive->Read(quatType, &mOri, ownerRef);
  archive->Read(vecType, &mPos, ownerRef);
  archive->Read(unitsType, &mUnits, ownerRef);

  bool hasSpace = false;
  archive->ReadBool(&hasSpace);
  mHasSpace = static_cast<std::uint8_t>(hasSpace ? 1 : 0);
}

/**
 * Writes fallback position (SCoordsVec2), orientation (Quaternionf), world position (Vector3f), unit set
 * (EntitySetTemplate<Unit>), and has-space flag to the archive via cached RType lookups.
 */
void STransportPickUpInfo::MemberSerialize(
  scfa::WriteArchive* const archive
) const
{
  if (!archive) {
    return;
  }

  static scfa::RType* const coordsType = scfa::LookupRType(typeid(SCoordsVec2));
  static scfa::RType* const quatType = scfa::LookupRType(typeid(moho::math::Quaternion<float>));
  static scfa::RType* const vecType = scfa::LookupRType(typeid(moho::math::Vector3<float>));
  static scfa::RType* const unitsType = scfa::LookupRType(typeid(EntitySetTemplate<Unit>));

  const scfa::RRef ownerRef{};
  archive->Write(coordsType, &mFallbackPos, ownerRef);
  archive->Write(quatType, &mOri, ownerRef);
  archive->Write(vecType, &mPos, ownerRef);
  archive->Write(unitsType, &mUnits, ownerRef);
  archive->WriteBool(mHasSpace != 0u);
}

namespace
{
  scfa::RType* gIAiTransportType = nullptr;

  [[nodiscard]] scfa::RType* ResolveIAiTransportType()
  {
    if (!IAiTransport::sType) {
      IAiTransport::sType = scfa::CachedLookup<IAiTransport>(gIAiTransportType);
    }
    return IAiTransport::sType;
  }

  [[nodiscard]] bool BlueprintBelongsToCategory(
    const RUnitBlueprint* const blueprint,
    const EntityCategorySet* const category
  ) noexcept
  {
    if (!blueprint || !category) {
      return false;
    }

    return category->ContainsBit(static_cast<std::uint32_t>(blueprint->mBlueprintOrdinal));
  }

  template <class TObject>
  [[nodiscard]] TObject* DecodeTrackedPointer(
    const scfa::TrackedPointerInfo& tracked,
    scfa::RType* const expectedType
  )
  {
    if (!tracked.object) {
      return nullptr;
    }

    if (tracked.type && expectedType) {
      scfa::RRef source{};
      source.mObj = tracked.object;
      source.mType = tracked.type;
      const scfa::RRef upcast = scfa::REF_UpcastPtr(source, expectedType);
      return static_cast<TObject*>(upcast.mObj);
    }

    return static_cast<TObject*>(tracked.object);
  }

  template <class TObject>
  [[nodiscard]] TObject* ReadPointerUnowned(
    scfa::ReadArchive* const archive,
    const scfa::RRef& ownerRef,
    scfa::RType* const expectedType
  )
  {
    const scfa::TrackedPointerInfo& tracked = scfa::ReadRawPointer(archive, ownerRef);
    return DecodeTrackedPointer<TObject>(tracked, expectedType);
  }

  template <class TObject>
  void WritePointerUnowned(
    scfa::WriteArchive* const archive,
    const TObject* const object,
    scfa::RType* const objectType,
    const scfa::RRef& ownerRef
  )
  {
    scfa::RRef objectRef{};
    objectRef.mObj = const_cast<TObject*>(object);
    objectRef.mType = object ? objectType : nullptr;
    scfa::WriteRawPointer(archive, objectRef, scfa::TrackedPointerState::Unowned, ownerRef);
  }

  [[nodiscard]] float DistSq(
    const moho::math::Vector3f& lhs,
    const moho::math::Vector3f& rhs
  ) noexcept
  {
    const float dx = lhs.x - rhs.x;
    const float dy = lhs.y - rhs.y;
    const float dz = lhs.z - rhs.z;
    return (dx * dx) + (dy * dy) + (dz * dz);
  }

  /**
   * Returns the greater integer value.
   */
  [[nodiscard]] int MaxInt(
    const int lhs,
    const int rhs
  ) noexcept
  {
    if (lhs < rhs) {
      return rhs;
    }
    return lhs;
  }

  [[nodiscard]] moho::math::Vector3f NormalizeXZ(
    const moho::math::Vector3f& vec
  ) noexcept
  {
    // `sqrtf(dz*dz + dx*dx)` compared against 1e-6f with `jbe` -- the length,
    // not the squared length, is tested -- then each lane scaled by
    // `1.0f / len`.
    const float len = std::sqrt((vec.z * vec.z) + (vec.x * vec.x));
    if (!(len > 1.0e-6f)) {
      return moho::math::Vector3f(0.0f, 0.0f, 0.0f);
    }
    const float invLen = 1.0f / len;
    return moho::math::Vector3f(vec.x * invLen, 0.0f, vec.z * invLen);
  }

  [[nodiscard]] SOCellPos InvalidCellPos() noexcept
  {
    SOCellPos out{};
    out.x = static_cast<std::int16_t>(0x8000);
    out.z = static_cast<std::int16_t>(0x8000);
    return out;
  }

  [[nodiscard]] SOCellPos CellPosFromWorldForUnit(
    const moho::math::Vector3f& worldPos,
    const Unit* const unit
  ) noexcept
  {
    if (!unit) {
      return InvalidCellPos();
    }

    const SFootprint& footprint = unit->GetFootprint();
    const int x = static_cast<int>(std::lrintf(worldPos.x - (static_cast<float>(footprint.mSizeX) * 0.5f)));
    const int z = static_cast<int>(std::lrintf(worldPos.z - (static_cast<float>(footprint.mSizeZ) * 0.5f)));

    SOCellPos out{};
    out.x = static_cast<std::int16_t>(x);
    out.z = static_cast<std::int16_t>(z);
    return out;
  }

  [[nodiscard]] const CAniSkel* ResolveUnitSkeleton(
    const Unit* const unit,
    std::shared_ptr<const CAniSkel>& holdSkel
  )
  {
    holdSkel = {};
    if (!unit || !unit->AniActor) {
      return nullptr;
    }

    holdSkel = unit->AniActor->GetSkeleton();
    return holdSkel.get();
  }

  [[nodiscard]] const SAniSkelBone* ResolveUnitBoneByIndex(
    const Unit* const unit,
    const unsigned int boneIndex
  )
  {
    std::shared_ptr<const CAniSkel> holdSkel{};
    const CAniSkel* const skeleton = ResolveUnitSkeleton(unit, holdSkel);
    if (!skeleton) {
      return nullptr;
    }

    return skeleton->GetBone(boneIndex);
  }

  /**
   * Initializes one reserved-transport-bone payload from transport/attach indices, links the weak-unit lane, copies one
   * reserved-bone vector payload, and returns the destination entry pointer.
   */
  SAiReservedTransportBone* InitReservedTransportBoneEntry(
    const unsigned int transportBoneIndex,
    const unsigned int attachBoneIndex,
    SAiReservedTransportBone* const destination,
    Unit* const reservedUnit,
    fa::vector<int> reservedBones
  )
  {
    destination->transportBoneIndex = transportBoneIndex;
    destination->attachBoneIndex = attachBoneIndex;
    destination->reservedUnit.ResetFromObject(reservedUnit);
    destination->reservedBones = reservedBones;
    return destination;
  }

} // namespace

scfa::RType* CAiTransportImpl::sType = nullptr;

/**
 * Builds baseline transport state and, for unit-bound construction, resolves
 * staging/teleport category flags and links transport entity sets into the sim DB.
 */
CAiTransportImpl::CAiTransportImpl(
  Unit* const unit
)
  : IAiTransport()
  , mUnit(unit)
  , mTeleportBeacon()
  , mStagingPlatform(0)
  , mTeleportation(0)
  , mAttachpoints(0)
  , mNextGeneric(0)
  , mLaunchAttachIndex(0)
  , mGenericOverflow(0)
  , mUnitSet30()
  , mStoredUnits()
  , mUnitSet80()
  , mReservedBones()
  , mPickupInfo()
  , mWaitingFormation(nullptr)
  , mPickupFacing(0.0f, 0.0f, 0.0f)
  , mGenericAttachPoints()
  , mClass1AttachPoints()
  , mClass2AttachPoints()
  , mClass3AttachPoints()
  , mClass4AttachPoints()
  , mClassSAttachPoints()
  , mLaunchAttachPoints()
{
  SetUpAttachPoints();

  if (!mUnit) {
    return;
  }

  Sim* const sim = mUnit->SimulationRef;
  if (!sim) {
    return;
  }

  if (sim->mRules) {
    const RUnitBlueprint* const blueprint = mUnit->GetBlueprint();
    const EntityCategorySet* const airStagingCategory = sim->mRules->GetEntityCategory("AIRSTAGINGPLATFORM");
    const EntityCategorySet* const podStagingCategory = sim->mRules->GetEntityCategory("PODSTAGINGPLATFORM");
    const bool isStagingTransport = BlueprintBelongsToCategory(blueprint, airStagingCategory) ||
      BlueprintBelongsToCategory(blueprint, podStagingCategory);
    mStagingPlatform = static_cast<std::uint8_t>(isStagingTransport ? 1u : 0u);

    const EntityCategorySet* const teleportCategory = sim->mRules->GetEntityCategory("TELEPORTATION");
    mTeleportation = static_cast<std::uint8_t>(BlueprintBelongsToCategory(blueprint, teleportCategory) ? 1u : 0u);
  }

  if (sim->mEntityDB) {
    sim->mEntityDB->RegisterEntitySet(mPickupInfo.mUnits);
    sim->mEntityDB->RegisterEntitySet(mUnitSet30);
    sim->mEntityDB->RegisterEntitySet(mStoredUnits);
    sim->mEntityDB->RegisterEntitySet(mUnitSet80);
  }
}

/**
 * Releases runtime waiting-formation state and destroys any still-live units
 * currently tracked in transport storage before normal member/base teardown.
 */
CAiTransportImpl::~CAiTransportImpl()
{
  TransportClearWaitingFormation();

  Entity* const* it = mStoredUnits.mVec.begin();
  Entity* const* const end = mStoredUnits.mVec.end();
  for (; it != end; ++it) {
    Unit* const storedUnit = static_cast<Unit*>(*it);
    if (!storedUnit || storedUnit->IsDead()) {
      continue;
    }

    static_cast<Entity*>(storedUnit)->Destroy();
  }
}

/**
 * Allocates one `CAiTransportImpl` object and publishes it via
 * `SerConstructResult::SetUnowned`.
 */
void CAiTransportImpl::MemberConstruct(
  scfa::ReadArchive&,
  const int,
  const scfa::RRef&,
  scfa::SerConstructResult& result
)
{
  result.SetUnowned(scfa::MakeRRef(new CAiTransportImpl()), 0u);
}

/**
 * Loads runtime transport state lanes from the read archive.
 */
void CAiTransportImpl::MemberDeserialize(
  scfa::ReadArchive* const archive
)
{
  if (!archive) {
    return;
  }

  const scfa::RRef ownerRef{};
  scfa::RType* const aiTransportType = ResolveIAiTransportType();
  SCFA_ASSERT(aiTransportType != nullptr);
  archive->Read(aiTransportType, static_cast<IAiTransport*>(this), ownerRef);

  mUnit = ReadPointerUnowned<Unit>(archive, ownerRef, scfa::RTypeOf<Unit>());

  scfa::RType* const weakUnitType = scfa::RTypeOf<WeakPtr<Unit>>();
  SCFA_ASSERT(weakUnitType != nullptr);
  archive->Read(weakUnitType, &mTeleportBeacon, ownerRef);

  bool boolValue = false;
  archive->ReadBool(&boolValue);
  mStagingPlatform = static_cast<std::uint8_t>(boolValue ? 1 : 0);
  archive->ReadBool(&boolValue);
  mTeleportation = static_cast<std::uint8_t>(boolValue ? 1 : 0);

  archive->ReadInt(&mAttachpoints);
  archive->ReadInt(&mNextGeneric);
  archive->ReadInt(&mLaunchAttachIndex);
  archive->ReadInt(&mGenericOverflow);

  scfa::RType* const entitySetType = scfa::RTypeOf<EntitySetTemplate<Unit>>();
  SCFA_ASSERT(entitySetType != nullptr);
  archive->Read(entitySetType, &mUnitSet30, ownerRef);
  archive->Read(entitySetType, &mStoredUnits, ownerRef);
  archive->Read(entitySetType, &mUnitSet80, ownerRef);

  scfa::RType* const reservedBoneVectorType = scfa::RTypeOf<fa::vector<SAiReservedTransportBone>>();
  SCFA_ASSERT(reservedBoneVectorType != nullptr);
  archive->Read(reservedBoneVectorType, &mReservedBones, ownerRef);

  scfa::RType* const pickupInfoType = scfa::RTypeOf<STransportPickUpInfo>();
  SCFA_ASSERT(pickupInfoType != nullptr);
  archive->Read(pickupInfoType, &mPickupInfo, ownerRef);

  mWaitingFormation = ReadPointerUnowned<IFormationInstance>(archive, ownerRef, scfa::RTypeOf<IFormationInstance>());

  scfa::RType* const vector3fType = scfa::RTypeOf<moho::math::Vector3<float>>();
  SCFA_ASSERT(vector3fType != nullptr);
  archive->Read(vector3fType, &mPickupFacing, ownerRef);

  scfa::RType* const attachPointVectorType = scfa::RTypeOf<fa::vector<SAttachPoint>>();
  SCFA_ASSERT(attachPointVectorType != nullptr);
  archive->Read(attachPointVectorType, &mGenericAttachPoints, ownerRef);
  archive->Read(attachPointVectorType, &mClass1AttachPoints, ownerRef);
  archive->Read(attachPointVectorType, &mClass2AttachPoints, ownerRef);
  archive->Read(attachPointVectorType, &mClass3AttachPoints, ownerRef);
  archive->Read(attachPointVectorType, &mClass4AttachPoints, ownerRef);
  archive->Read(attachPointVectorType, &mClassSAttachPoints, ownerRef);
  archive->Read(attachPointVectorType, &mLaunchAttachPoints, ownerRef);
}

/**
 * Saves runtime transport state lanes into the write archive.
 */
void CAiTransportImpl::MemberSerialize(
  scfa::WriteArchive* const archive
) const
{
  if (!archive) {
    return;
  }

  const scfa::RRef ownerRef{};
  scfa::RType* const aiTransportType = ResolveIAiTransportType();
  SCFA_ASSERT(aiTransportType != nullptr);
  archive->Write(aiTransportType, static_cast<const IAiTransport*>(this), ownerRef);

  WritePointerUnowned(archive, mUnit, scfa::RTypeOf<Unit>(), ownerRef);

  scfa::RType* const weakUnitType = scfa::RTypeOf<WeakPtr<Unit>>();
  SCFA_ASSERT(weakUnitType != nullptr);
  archive->Write(weakUnitType, &mTeleportBeacon, ownerRef);

  archive->WriteBool(mStagingPlatform != 0u);
  archive->WriteBool(mTeleportation != 0u);
  archive->WriteInt(mAttachpoints);
  archive->WriteInt(mNextGeneric);
  archive->WriteInt(mLaunchAttachIndex);
  archive->WriteInt(mGenericOverflow);

  scfa::RType* const entitySetType = scfa::RTypeOf<EntitySetTemplate<Unit>>();
  SCFA_ASSERT(entitySetType != nullptr);
  archive->Write(entitySetType, &mUnitSet30, ownerRef);
  archive->Write(entitySetType, &mStoredUnits, ownerRef);
  archive->Write(entitySetType, &mUnitSet80, ownerRef);

  scfa::RType* const reservedBoneVectorType = scfa::RTypeOf<fa::vector<SAiReservedTransportBone>>();
  SCFA_ASSERT(reservedBoneVectorType != nullptr);
  archive->Write(reservedBoneVectorType, &mReservedBones, ownerRef);

  scfa::RType* const pickupInfoType = scfa::RTypeOf<STransportPickUpInfo>();
  SCFA_ASSERT(pickupInfoType != nullptr);
  archive->Write(pickupInfoType, &mPickupInfo, ownerRef);

  WritePointerUnowned(archive, mWaitingFormation, scfa::RTypeOf<IFormationInstance>(), ownerRef);

  scfa::RType* const vector3fType = scfa::RTypeOf<moho::math::Vector3<float>>();
  SCFA_ASSERT(vector3fType != nullptr);
  archive->Write(vector3fType, &mPickupFacing, ownerRef);

  scfa::RType* const attachPointVectorType = scfa::RTypeOf<fa::vector<SAttachPoint>>();
  SCFA_ASSERT(attachPointVectorType != nullptr);
  archive->Write(attachPointVectorType, &mGenericAttachPoints, ownerRef);
  archive->Write(attachPointVectorType, &mClass1AttachPoints, ownerRef);
  archive->Write(attachPointVectorType, &mClass2AttachPoints, ownerRef);
  archive->Write(attachPointVectorType, &mClass3AttachPoints, ownerRef);
  archive->Write(attachPointVectorType, &mClass4AttachPoints, ownerRef);
  archive->Write(attachPointVectorType, &mClassSAttachPoints, ownerRef);
  archive->Write(attachPointVectorType, &mLaunchAttachPoints, ownerRef);
}

bool CAiTransportImpl::TransportIsAirStagingPlatform() const
{
  return mStagingPlatform != 0;
}

bool CAiTransportImpl::TransportIsTeleporter() const
{
  return mTeleportation != 0;
}

EntitySetTemplate<Unit> CAiTransportImpl::TransportGetLoadedUnits(
  const bool includeFutureLoad
) const
{
  EntitySetTemplate<Unit> out{};
  if (!mUnit) {
    return out;
  }

  const fa::vector<Entity*>& attached = mUnit->GetAttachedEntities();
  for (Entity* const* it = attached.begin(); it != attached.end(); ++it) {
    // Non-unit attachments are filtered through IsUnit().
    Unit* const attachedUnit = (*it)->IsUnit();
    if (!attachedUnit) {
      continue;
    }

    if (attachedUnit->IsInCategory("UPGRADE")) {
      continue;
    }
    if (attachedUnit->IsUnitState(UNITSTATE_Refueling)) {
      continue;
    }
    if (includeFutureLoad && TransportIsStoredUnit(attachedUnit)) {
      continue;
    }

    (void)out.Add(attachedUnit);
  }

  return out;
}

void CAiTransportImpl::TransportAddPickupUnits(
  const EntitySetTemplate<Unit>& units,
  const SCoordsVec2 fallbackPos
)
{
  for (Unit* const unit : units) {
    if (unit) {
      TransportRemovePickupUnit(unit, false);
    }
  }

  if (!mUnit) {
    return;
  }

  moho::math::Vector3f pickupFacing{};
  if (mAttachpoints == 1 && units.Size() == 1u) {
    Unit* const onlyUnit = *units.begin();
    if (onlyUnit) {
      pickupFacing = moho::QuatForwardAxis(onlyUnit->GetTransform().orient_);
    }
  } else {
    const moho::math::Vector3f& transportPos = mUnit->GetPosition();
    pickupFacing =
      NormalizeXZ(moho::math::Vector3f(fallbackPos.x - transportPos.x, 0.0f, fallbackPos.z - transportPos.z));
  }

  mPickupFacing = pickupFacing;
  mPickupInfo.mFallbackPos = fallbackPos;
  mPickupInfo.mPos = moho::math::Vector3f(fallbackPos.x, mUnit->GetPosition().y, fallbackPos.z);
  // COORDS_Orient on the facing, for both branches.
  mPickupInfo.mOri = COORDS_Orient(pickupFacing);
  mPickupInfo.mUnits = units;
  mPickupInfo.mHasSpace = 0;
}

void CAiTransportImpl::TransportRemovePickupUnit(
  Unit* const unit,
  const bool clearReservation
)
{
  mPickupInfo.RemoveUnit(unit);
  if (clearReservation) {
    TransportRemoveUnitReservation(unit);
  }
}

namespace
{
  /**
   * Erases one reservation slot from `mReservedBones` and returns the next
   * iterator lane for erase-while-iterating loops.
   */
  [[nodiscard]] SAiReservedTransportBone* EraseReservedTransportBoneAndAdvance(
    fa::vector<SAiReservedTransportBone>& reservations,
    SAiReservedTransportBone* const it
  )
  {
    return reservations.erase(it);
  }
} // namespace

void CAiTransportImpl::TransportRemoveUnitReservation(
  Unit* const unit
)
{
  for (SAiReservedTransportBone* it = mReservedBones.begin(); it != mReservedBones.end();) {
    Unit* const reserved = it->reservedUnit.GetObjectPtr();
    if (!reserved || reserved == unit) {
      it = EraseReservedTransportBoneAndAdvance(mReservedBones, it);
    } else {
      ++it;
    }
  }
}

void CAiTransportImpl::TransportUnreserveUnattachedSpots()
{
  for (SAiReservedTransportBone* it = mReservedBones.begin(); it != mReservedBones.end();) {
    Unit* const reserved = it->reservedUnit.GetObjectPtr();
    if (!reserved) {
      it = EraseReservedTransportBoneAndAdvance(mReservedBones, it);
      continue;
    }

    Unit* const transportedBy = reserved->TransportedByRef.GetObjectPtr();
    if (transportedBy != mUnit) {
      it = EraseReservedTransportBoneAndAdvance(mReservedBones, it);
      continue;
    }

    ++it;
  }
}

unsigned int CAiTransportImpl::TransportGetPickupUnitCount() const
{
  unsigned int count = 0;
  for (Unit* const unit : mPickupInfo.mUnits) {
    if (unit && !unit->IsDead()) {
      ++count;
    }
  }
  return count;
}

EntitySetTemplate<Unit> CAiTransportImpl::TransportGetPickupUnits()
{
  EntitySetTemplate<Unit> out(mPickupInfo.mUnits);
  if (mWaitingFormation) {
    for (Unit* const unit : mUnitSet30) {
      if (unit && !unit->IsDead()) {
        (void)out.Add(unit);
      }
    }
  }
  return out;
}

bool CAiTransportImpl::TransportIsUnitAssignedForPickup(
  Unit* const unit
) const
{
  return mPickupInfo.HasUnit(unit);
}

SOCellPos CAiTransportImpl::TransportGetPickupUnitPos(
  Unit* const unit
) const
{
  const SAiReservedTransportBone* const reservedBone = GetReservedBone(unit);
  if (!reservedBone || !mUnit) {
    return InvalidCellPos();
  }

  moho::math::Vector3f worldPos = mPickupInfo.mPos;
  if (mAttachpoints != 1) {
    const VTransform localTransform = mUnit->GetBoneLocalTransform(static_cast<int>(reservedBone->transportBoneIndex));
    moho::math::Vector3f rotated{};
    MultQuadVec(&rotated, &localTransform.pos_, &mPickupInfo.mOri);
    worldPos.x += rotated.x * 2.0f;
    worldPos.z += rotated.z * 2.0f;
  }

  return CellPosFromWorldForUnit(worldPos, unit);
}

bool CAiTransportImpl::TransportCanCarryUnit(
  Unit* const unit
) const
{
  if (!unit || !unit->IsMobile()) {
    return false;
  }

  if (mStagingPlatform != 0) {
    if (!unit->mIsAir) {
      return false;
    }
  } else if (unit->mIsAir) {
    return false;
  }

  if (unit->IsInCategory("COMMAND") && (!mUnit || !mUnit->IsInCategory("CANTRANSPORTCOMMANDER"))) {
    return false;
  }

  if (!mUnit) {
    return false;
  }

  const RUnitBlueprint* const unitBlueprint = unit->GetBlueprint();
  const RUnitBlueprint* const transportBlueprint = mUnit->GetBlueprint();
  if (!unitBlueprint || !transportBlueprint) {
    return false;
  }

  const int transportClass = unitBlueprint->Transport.TransportClass;
  if (transportBlueprint->Transport.ClassGenericUpTo >= transportClass && !mGenericAttachPoints.empty()) {
    return true;
  }

  const int attachCount = static_cast<int>(
    (transportBlueprint->Transport.ClassGenericUpTo != 0) ? mGenericAttachPoints.size() : mClass1AttachPoints.size()
  );

  switch (transportClass) {
  case 1:
    return attachCount > 0;
  case 2:
    return transportBlueprint->Transport.Class2AttachSize != 0 &&
      attachCount >= transportBlueprint->Transport.Class2AttachSize;
  case 3:
    return transportBlueprint->Transport.Class3AttachSize != 0 &&
      attachCount >= transportBlueprint->Transport.Class3AttachSize;
  case 4:
    return transportBlueprint->Transport.Class4AttachSize != 0 &&
      attachCount > transportBlueprint->Transport.Class4AttachSize;
  default:
    return false;
  }
}

void CAiTransportImpl::TransportRemoveFromWaitingList(
  Unit* const unit
)
{
  (void)mUnitSet30.Remove(unit);
}

EntitySetTemplate<Unit> CAiTransportImpl::TransportGetUnitsWaitingForPickup() const
{
  return mUnitSet30;
}

IFormationInstance* CAiTransportImpl::TransportGetWaitingFormation() const
{
  return mWaitingFormation;
}

void CAiTransportImpl::TransportGenerateWaitingFormationForUnits(
  const EntitySetTemplate<Unit>& units
)
{
  // The set's vector takes `units`' contents (`AddAll`, a replace, not a
  // merge).
  mUnitSet30 = units;
  if (!mUnit || !mUnit->SimulationRef || !mUnit->SimulationRef->mFormationDB) {
    return;
  }

  const RUnitBlueprint* const blueprint = mUnit->GetBlueprint();
  const char* const formationName = blueprint ? blueprint->AI.GuardFormationName.c_str() : nullptr;
  if (!formationName) {
    return;
  }

  SCoordsVec2 center{};
  const moho::math::Vector3f& unitPos = mUnit->GetPosition();
  center.x = unitPos.x;
  center.z = unitPos.z;

  moho::math::Quaternionf orientation(0.0f, 0.0f, 0.0f, 0.0f);
  if (mUnit->IsMobile()) {
    orientation = mUnit->GetTransform().orient_;
  }

  CAiFormationDBImpl* const formationDB = mUnit->SimulationRef->mFormationDB;
  // The formation is built straight from `mUnitSet30`.
  auto* const formation = formationDB->NewFormation(
    &mUnitSet30, formationName, &center, orientation.x, orientation.y, orientation.z, orientation.w, 2
  );
  mWaitingFormation = formation;
}

void CAiTransportImpl::TransportClearWaitingFormation()
{
  if (mWaitingFormation) {
    delete mWaitingFormation;
    mWaitingFormation = nullptr;
  }

  mUnitSet30.Clear();
}

/**
 * Walks the transport skeleton and classifies attach bones by name token into
 * class-specific attach vectors used by transport slot assignment.
 */
void CAiTransportImpl::SetUpAttachPoints()
{
  if (!mUnit || !mUnit->AniActor) {
    return;
  }

  const std::shared_ptr<const CAniSkel> skeletonHandle = mUnit->AniActor->GetSkeleton();
  const CAniSkel* const skeleton = skeletonHandle.get();
  if (!skeleton) {
    return;
  }

  const SAniSkelBone* const bonesBegin = skeleton->mBones.begin();
  const SAniSkelBone* const bonesEnd = skeleton->mBones.end();
  const unsigned int boneCount = static_cast<unsigned int>(bonesEnd - bonesBegin);

  for (unsigned int boneIndex = 0; boneIndex < boneCount; ++boneIndex) {
    const SAniSkelBone* const bone = skeleton->GetBone(boneIndex);
    if (!bone || !bone->mBoneName) {
      continue;
    }

    const VTransform localTransform = mUnit->GetBoneLocalTransform(static_cast<int>(boneIndex));
    SAttachPoint attachPoint{};
    attachPoint.index = boneIndex;
    attachPoint.localPos = localTransform.pos_;
    attachPoint.distSq = 0.0f;

    fa::vector<SAttachPoint>* targetList = nullptr;
    if (std::strstr(bone->mBoneName, "Launchpoint")) {
      targetList = &mLaunchAttachPoints;
    } else if (std::strstr(bone->mBoneName, "Attachpoint_Spr")) {
      ++mAttachpoints;
      if (mUnit->GetBlueprint()->Transport.ClassGenericUpTo < 4) {
        targetList = &mClass4AttachPoints;
      } else {
        targetList = &mGenericAttachPoints;
      }
    } else if (std::strstr(bone->mBoneName, "Attachpoint_Lrg")) {
      ++mAttachpoints;
      if (mUnit->GetBlueprint()->Transport.ClassGenericUpTo < 3) {
        targetList = &mClass3AttachPoints;
      } else {
        targetList = &mGenericAttachPoints;
      }
    } else if (std::strstr(bone->mBoneName, "Attachpoint_Med")) {
      ++mAttachpoints;
      if (mUnit->GetBlueprint()->Transport.ClassGenericUpTo < 2) {
        targetList = &mClass2AttachPoints;
      } else {
        targetList = &mGenericAttachPoints;
      }
    } else if (std::strstr(bone->mBoneName, "Attachpoint")) {
      ++mAttachpoints;
      if (mUnit->GetBlueprint()->Transport.ClassGenericUpTo < 1) {
        targetList = &mClass1AttachPoints;
      } else {
        targetList = &mGenericAttachPoints;
      }
    } else if (std::strstr(bone->mBoneName, "AttachSpecial")) {
      targetList = &mClassSAttachPoints;
    }

    if (targetList) {
      targetList->push_back(attachPoint);
    }
  }
}

const SAiReservedTransportBone* CAiTransportImpl::GetReservedBone(
  Unit* const unit
) const
{
  for (const SAiReservedTransportBone* it = mReservedBones.begin(); it != mReservedBones.end(); ++it) {
    if (it->reservedUnit.GetObjectPtr() == unit) {
      return it;
    }
  }
  return nullptr;
}

int CAiTransportImpl::GetBestAttachPoint(
  Unit* const unit
) const
{
  if (!unit) {
    return -1;
  }

  // The bone this resolves is the one the carried unit hangs by
  // (`SEntAttachInfo::mChildBoneIndex`), so it has to come out of the carried
  // unit's own skeleton; reading the transport's returned a bone index that
  // means nothing on the passenger.
  std::shared_ptr<const CAniSkel> holdSkel{};
  const CAniSkel* const skeleton = ResolveUnitSkeleton(unit, holdSkel);
  const int attachPointIndex = skeleton ? skeleton->FindBoneIndex("AttachPoint") : -1;

  // A flier with no "AttachPoint" bone hangs by its root (0); everything else
  // keeps `-1`, which `Unit::GetBoneLocalTransform` resolves to the blueprint's
  // centre-height anchor. Testing `Transport.AirClass` -- which land units set
  // to say they are air-transportable -- forced those passengers onto bone 0
  // instead.
  if (attachPointIndex < 0) {
    const RUnitBlueprint* const blueprint = unit->GetBlueprint();
    if (blueprint && blueprint->Air.CanFly != 0) {
      return 0;
    }
  }

  return attachPointIndex;
}

bool CAiTransportImpl::TransportValidateType(
  const RUnitBlueprint* const unitBlueprint
) const
{
  if (!unitBlueprint || !mUnit) {
    return false;
  }

  const bool isAirClass = unitBlueprint->Transport.AirClass != 0;
  if (mStagingPlatform != 0 && !isAirClass) {
    return false;
  }
  if (mStagingPlatform != 0 || !isAirClass) {
    return true;
  }

  const Sim* const sim = mUnit->SimulationRef;
  if (!sim || !sim->mRules) {
    return false;
  }

  const EntityCategorySet* const category = sim->mRules->GetEntityCategory("TRANSPORTATION");
  if (!category) {
    return false;
  }

  const std::uint32_t ordinal = static_cast<std::uint32_t>(unitBlueprint->mBlueprintOrdinal);
  const auto it = category->FindWord(ordinal >> 5u);
  if (it == category->WordEnd()) {
    return false;
  }

  return (((*it) >> (ordinal & 0x1Fu)) & 1u) != 0u;
}

/**
 * Rebuilds one destination attach-point vector from the source vector —
 * the VC8 helper-constructor shape expressed as `operator=`.
 */
fa::vector<SAttachPoint>* CAiTransportImpl::CopyAttachPointVector(
  const fa::vector<SAttachPoint>& source,
  fa::vector<SAttachPoint>& destination
)
{
  destination = source;
  return &destination;
}

void CAiTransportImpl::TransportFindAttachList(
  const int unitClass,
  fa::vector<SAttachPoint>& attachPoints,
  fa::vector<SAttachPoint>& outAttachPoints,
  int& outAttachSize
)
{
  const RUnitBlueprint* const blueprint = (mUnit != nullptr) ? mUnit->GetBlueprint() : nullptr;
  if (!blueprint) {
    attachPoints.clear();
    outAttachPoints.clear();
    outAttachSize = 0;
    return;
  }

  if (unitClass > blueprint->Transport.ClassGenericUpTo) {
    switch (unitClass) {
    case static_cast<int>(ETransportClass::TRANSPORTCLASS_1):
      (void)CopyAttachPointVector(mClass1AttachPoints, attachPoints);
      break;
    case static_cast<int>(ETransportClass::TRANSPORTCLASS_2):
      (void)CopyAttachPointVector(mClass2AttachPoints, attachPoints);
      outAttachSize = blueprint->Transport.Class2AttachSize;
      break;
    case static_cast<int>(ETransportClass::TRANSPORTCLASS_3):
      (void)CopyAttachPointVector(mClass3AttachPoints, attachPoints);
      outAttachSize = blueprint->Transport.Class3AttachSize;
      break;
    case static_cast<int>(ETransportClass::TRANSPORTCLASS_4):
      (void)CopyAttachPointVector(mClass4AttachPoints, attachPoints);
      outAttachSize = blueprint->Transport.Class4AttachSize;
      [[fallthrough]];
    case static_cast<int>(ETransportClass::TRANSPORTCLASS_SPECIAL):
      (void)CopyAttachPointVector(mClassSAttachPoints, attachPoints);
      outAttachSize = blueprint->Transport.ClassSAttachSize;
      break;
    default:
      break;
    }
  } else {
    (void)CopyAttachPointVector(mGenericAttachPoints, attachPoints);
  }

  // The tail picks the *source of the hook list*, and it never touches the
  // class attach list selected above:
  //
  //   if ( *outAttachSize ) {
  //     src = &mClass1AttachPoints;
  //     if ( class1 is empty ) src = &mGenericAttachPoints;
  //   }
  //   vector_SAttachPoint::cpy(src, outAttachPoints);
  //
  // so a non-zero attach size makes the hooks the transport's fine-grained
  // Class1 (or Generic) bones while `attachPoints` stays the coarse per-class
  // list the caller iterates. Testing `== 0` and copying into `attachPoints`
  // inverted both halves: it overwrote the class list with Class1's whenever
  // the blueprint declared no attach size, and otherwise left the hooks equal
  // to the class list. `GetClosestAttachPointsTo` then had fewer hooks than
  // the requested attach size for every multi-slot class, returned an empty
  // candidate set, and `TransportAssignSlot` refused every such unit -- so
  // `CUnitLoadUnits::DoTask` assigned no slots, `mReadyUnitCount` stayed 0,
  // and the transport had nothing to pick up.
  const fa::vector<SAttachPoint>* hookSource = &attachPoints;
  if (outAttachSize != 0) {
    hookSource = mClass1AttachPoints.empty() ? &mGenericAttachPoints : &mClass1AttachPoints;
  }

  (void)CopyAttachPointVector(*hookSource, outAttachPoints);
}

fa::vector<int> CAiTransportImpl::GetClosestAttachPointsTo(
  fa::vector<SAttachPoint> attachPoints,
  const int hookIndex,
  int attachSize
)
{
  fa::vector<int> result{};
  if (attachSize <= 0) {
    return result;
  }

  if (attachSize == 1) {
    result.push_back(hookIndex);
    return result;
  }

  if (!mUnit || attachPoints.size() < static_cast<std::size_t>(attachSize)) {
    return result;
  }

  const VTransform hookTransform = mUnit->GetBoneLocalTransform(hookIndex);
  for (SAttachPoint* it = attachPoints.begin(); it != attachPoints.end(); ++it) {
    const VTransform attachTransform = mUnit->GetBoneLocalTransform(static_cast<int>(it->index));
    it->distSq = DistSq(attachTransform.pos_, hookTransform.pos_);
  }

  // One `sort` call: the small-range insertion pass and the introsort above it
  // are both inside `fa::sort`.
  fa::sort(attachPoints.begin(), attachPoints.end(), [](const SAttachPoint& lhs, const SAttachPoint& rhs) {
    return lhs.distSq < rhs.distSq;
  });

  for (const SAttachPoint* it = attachPoints.begin(); it != attachPoints.end() && attachSize > 0; ++it, --attachSize) {
    result.push_back(static_cast<int>(it->index));
  }

  return result;
}

bool CAiTransportImpl::IsBoneReserved(
  fa::vector<int> boneIndices
)
{
  for (const SAiReservedTransportBone* reserved = mReservedBones.begin(); reserved != mReservedBones.end();
       ++reserved) {
    for (const int* candidate = boneIndices.begin(); candidate != boneIndices.end(); ++candidate) {
      for (const int* reservedBone = reserved->reservedBones.begin(); reservedBone != reserved->reservedBones.end();
           ++reservedBone) {
        if (*candidate == *reservedBone) {
          return true;
        }
      }
    }
  }

  return false;
}

void CAiTransportImpl::ReserveBone(
  const unsigned int bestAttachBoneIndex,
  Unit* const unit,
  const unsigned int transportBoneIndex,
  fa::vector<int> boneIndices
)
{
  // One reservation per entry of `boneIndices` (the counter lives in the first
  // argument slot), each inserted at `mReservedBones.begin()`.
  for (int index = 0; index < static_cast<int>(boneIndices.size()); ++index) {
    SAiReservedTransportBone reservation{};
    (void)InitReservedTransportBoneEntry(transportBoneIndex, bestAttachBoneIndex, &reservation, unit, boneIndices);
    (void)mReservedBones.insert(mReservedBones.begin(), reservation);
  }
}

bool CAiTransportImpl::TransportHasSpaceFor(
  const RUnitBlueprint* const unitBlueprint
)
{
  if (!TransportValidateType(unitBlueprint)) {
    return false;
  }

  fa::vector<SAttachPoint> attachVec{};
  fa::vector<SAttachPoint> hookVec{};
  int attachSize = 1;
  TransportFindAttachList(unitBlueprint->Transport.TransportClass, attachVec, hookVec, attachSize);
  if (attachVec.empty()) {
    return false;
  }

  attachSize = MaxInt(1, attachSize);
  for (const SAttachPoint* it = attachVec.begin(); it != attachVec.end(); ++it) {
    fa::vector<int> candidate = GetClosestAttachPointsTo(hookVec, static_cast<int>(it->index), attachSize);
    if (!candidate.empty() && !IsBoneReserved(candidate)) {
      return true;
    }
  }

  return false;
}

bool CAiTransportImpl::TransportAssignSlot(
  Unit* const unit,
  const int hookIndex
)
{
  if (!unit || !TransportValidateType(unit->GetBlueprint())) {
    return false;
  }

  // `GetBestAttachPoint` returns `-1` for "no attach bone", and
  // `AttachUnitToBone` reads it back signed into `mChildBoneIndex`.
  const auto bestAttachBoneIndex = static_cast<unsigned int>(GetBestAttachPoint(unit));
  fa::vector<SAttachPoint> attachVec{};
  fa::vector<SAttachPoint> hookVec{};
  int attachSize = 1;
  TransportFindAttachList(unit->GetBlueprint()->Transport.TransportClass, attachVec, hookVec, attachSize);

  if (hookIndex >= 0) {
    const int normalizedAttachSize = MaxInt(1, attachSize);
    fa::vector<int> candidate = GetClosestAttachPointsTo(hookVec, hookIndex, normalizedAttachSize);
    if (candidate.empty() || IsBoneReserved(candidate)) {
      return false;
    }
    ReserveBone(bestAttachBoneIndex, unit, static_cast<unsigned int>(hookIndex), candidate);
    return true;
  }

  if (attachVec.empty()) {
    return false;
  }

  attachSize = MaxInt(1, attachSize);
  for (const SAttachPoint* it = attachVec.begin(); it != attachVec.end(); ++it) {
    fa::vector<int> candidate = GetClosestAttachPointsTo(hookVec, static_cast<int>(it->index), attachSize);
    if (candidate.empty() || IsBoneReserved(candidate)) {
      continue;
    }

    ReserveBone(bestAttachBoneIndex, unit, it->index, candidate);
    return true;
  }

  return false;
}

void CAiTransportImpl::AttachUnitToBone(
  Unit* const unit,
  const unsigned int transportBoneIndex,
  const unsigned int attachBoneIndex
)
{
  if (!unit) {
    return;
  }

  SEntAttachInfo attachInfo;
  attachInfo.mParentBoneIndex = static_cast<std::int32_t>(transportBoneIndex);
  attachInfo.mChildBoneIndex = static_cast<std::int32_t>(attachBoneIndex);
  attachInfo.TargetWeakLink().ResetFromObject(static_cast<Entity*>(mUnit));

  (void)unit->AttachTo(attachInfo);
  TransportRemovePickupUnit(unit, false);

  if (unit->AiNavigator) {
    unit->AiNavigator->AbortMove();
  }

  const SAniSkelBone* const transportBone = ResolveUnitBoneByIndex(mUnit, transportBoneIndex);
  if (transportBone) {
    mUnit->RunScriptStringUnit("OnTransportAttach", transportBone->mBoneName, unit);
  }
  BroadcastEvent(AITRANSPORTEVENT_Load);
}

bool CAiTransportImpl::TransportAttachUnit(
  Unit* const unit
)
{
  if (!unit) {
    return false;
  }

  if (mTeleportation != 0) {
    TransportRemovePickupUnit(unit, true);
    return true;
  }

  const SAiReservedTransportBone* const reservedBone = GetReservedBone(unit);
  if (!reservedBone) {
    return false;
  }

  AttachUnitToBone(unit, reservedBone->transportBoneIndex, reservedBone->attachBoneIndex);
  unit->TransportedByRef.ResetFromObject(mUnit);

  if (unit->AiNavigator) {
    unit->AiNavigator->AbortMove();
  }

  return true;
}

bool CAiTransportImpl::TransportDetachUnit(
  Unit* const unit
)
{
  if (!unit || !mUnit) {
    return false;
  }

  Entity* const expectedParent = static_cast<Entity*>(mUnit);
  Entity* const actualParent = unit->mAttachInfo.GetAttachTargetEntity();
  if (actualParent != expectedParent) {
    scfa::Logf("Transport tried to detach a unit which is not attached.");

    const RUnitBlueprint* const unitBlueprint = unit->GetBlueprint();
    const RUnitBlueprint* const transportBlueprint = mUnit->GetBlueprint();
    const char* const unitName = unitBlueprint ? unitBlueprint->mBlueprintId.c_str() : "<unknown-unit>";
    const char* const transportName =
      transportBlueprint ? transportBlueprint->mBlueprintId.c_str() : "<unknown-transport>";
    scfa::Logf("Transport: %s, unit is %s", transportName, unitName);

    if (unit->IsDead()) {
      scfa::Logf("Trying to detach a dead unit!!!");
    }
  }

  if (mUnit->mVarDat.mLayerMask == LAYER_Air) {
    const Sim* const sim = mUnit->SimulationRef;
    if (!sim || !sim->mOGrid) {
      return false;
    }

    const SFootprint& footprint = unit->GetFootprint();
    const moho::math::Vector3f& worldPos = unit->GetPosition();
    const SCoordsVec2 worldPos2D{worldPos.x, worldPos.z};
    if (footprint.FitsAt(worldPos2D, *sim->mOGrid) == static_cast<EOccupancyCaps>(0u)) {
      return false;
    }
  }

  const int detachedBoneIndex = unit->mAttachInfo.mParentBoneIndex;
  (void)unit->DetachFrom(expectedParent, false);
  TransportRemovePickupUnit(unit, true);
  unit->TransportedByRef.ResetFromObject(nullptr);

  const SAniSkelBone* detachedBone = nullptr;
  if (detachedBoneIndex >= 0) {
    detachedBone = ResolveUnitBoneByIndex(mUnit, static_cast<unsigned int>(detachedBoneIndex));
  }
  if (detachedBone) {
    mUnit->RunScriptStringUnit("OnTransportDetach", detachedBone->mBoneName, unit);
  }
  BroadcastEvent(AITRANSPORTEVENT_Unload);

  if (unit->AiNavigator) {
    unit->AiNavigator->AbortMove();
  }

  return true;
}

EntitySetTemplate<Unit> CAiTransportImpl::TransportDetachAllUnits(
  const bool clearReservations
)
{
  EntitySetTemplate<Unit> detached{};
  EntitySetTemplate<Unit> storedToDestroy{};
  if (!mUnit) {
    return detached;
  }

  const bool requiresAirFitCheck = !clearReservations && (mUnit->mVarDat.mLayerMask == LAYER_Air);
  Sim* const sim = mUnit->SimulationRef;
  COGrid* const oGrid = sim ? sim->mOGrid : nullptr;

  const fa::vector<Entity*>& attachedCopy = mUnit->GetAttachedEntities();
  for (Entity* const* it = attachedCopy.begin(); it != attachedCopy.end(); ++it) {
    // Attachments include non-unit entities (Lua Entity helpers, shields,
    // effect dummies).
    Unit* const unit = (*it)->IsUnit();
    if (!unit || unit->IsDead()) {
      continue;
    }

    if (requiresAirFitCheck) {
      if (!oGrid) {
        continue;
      }

      const moho::math::Vector3f& worldPos = unit->GetPosition();
      const SCoordsVec2 worldPos2D{worldPos.x, worldPos.z};
      const SFootprint& footprint = unit->GetFootprint();
      if (footprint.FitsAt(worldPos2D, *oGrid) == static_cast<EOccupancyCaps>(0u)) {
        continue;
      }
    }

    if (TransportIsStoredUnit(unit)) {
      (void)storedToDestroy.Add(unit);
    } else {
      (void)detached.Add(unit);
    }
  }

  CRandomStream* const random = sim ? sim->mRngState : nullptr;
  for (Unit* const unit : detached) {
    if (!unit) {
      continue;
    }

    if (clearReservations) {
      // `fild` (+2^32 when negative), `fmul 2^-32`, `fcompi` against 0.99f,
      // kill-check taken when 0.99f > roll. Under the engine's _PC_24 control
      // word the fadd/fmul round to single, which is exactly ToUnitFloat's
      // single rounding of the exact product.
      const float roll = random ? CMersenneTwister::ToUnitFloat(random->twister.NextUInt32()) : 1.0f;
      if (roll < 0.99f) {
        if (unit->RunScriptUnitBool("CheckCanBeKilled", unit)) {
          unit->Kill(static_cast<Entity*>(mUnit), "Damage", 0.0f);
          continue;
        }

        if (unit->IsInCategory("COMMAND") && unit->RunScriptUnitBool("CheckCanTakeDamage", unit)) {
          unit->RunScriptUnitOnDamage(mUnit, 10000, false);
          continue;
        }
      }
    }

    (void)TransportDetachUnit(unit);
  }

  for (Unit* const unit : storedToDestroy) {
    if (!unit) {
      continue;
    }

    unit->RunScript("DestroyedOnTransport");
    unit->Destroy();
  }

  return detached;
}

void CAiTransportImpl::TransportAtPickupPosition()
{
  mPickupInfo.mHasSpace = 1;
}

bool CAiTransportImpl::TransportIsReadyForUnit(
  Unit* const unit
) const
{
  return mPickupInfo.mHasSpace != 0 && mPickupInfo.HasUnit(unit);
}

int CAiTransportImpl::TransportGetAttachBone(
  Unit* const unit
) const
{
  const SAiReservedTransportBone* const reserved = GetReservedBone(unit);
  return reserved ? static_cast<int>(reserved->transportBoneIndex) : -1;
}

SOCellPos CAiTransportImpl::TransportGetAttachPosition(
  Unit* const unit
) const
{
  const SAiReservedTransportBone* const reserved = GetReservedBone(unit);
  if (!reserved || !mUnit) {
    return InvalidCellPos();
  }

  const VTransform localTransform = mUnit->GetBoneLocalTransform(static_cast<int>(reserved->transportBoneIndex));
  const moho::math::Quaternionf unitOrientation = mUnit->GetTransform().orient_;
  moho::math::Vector3f rotated{};
  MultQuadVec(&rotated, &localTransform.pos_, &unitOrientation);
  moho::math::Vector3f world = mUnit->GetPosition();
  world.x += rotated.x;
  world.z += rotated.z;
  return CellPosFromWorldForUnit(world, unit);
}

moho::math::Vector3f CAiTransportImpl::TransportGetAttachBonePosition(
  Unit* const unit
) const
{
  const SAiReservedTransportBone* const reserved = GetReservedBone(unit);
  if (!reserved || !mUnit) {
    return moho::math::Vector3f(0.0f, 0.0f, 0.0f);
  }

  const VTransform localTransform = mUnit->GetBoneLocalTransform(static_cast<int>(reserved->transportBoneIndex));
  const moho::math::Quaternionf unitOrientation = mUnit->GetTransform().orient_;
  moho::math::Vector3f rotated{};
  MultQuadVec(&rotated, &localTransform.pos_, &unitOrientation);
  const moho::math::Vector3f base = mUnit->GetPosition();
  return moho::math::Vector3f(base.x + rotated.x, base.y + rotated.y, base.z + rotated.z);
}

VTransform CAiTransportImpl::TransportGetAttachBoneTransform(
  Unit* const unit
) const
{
  const SAiReservedTransportBone* const reserved = GetReservedBone(unit);
  if (reserved && mUnit) {
    return mUnit->GetBoneWorldTransform(static_cast<int>(reserved->transportBoneIndex));
  }
  return mUnit ? mUnit->GetTransform() : VTransform{};
}

/**
 * `VAxes3::vZ` is the scalar-first rotation matrix's row 0 (see `VAxes3::VAxes3`'s doc comment in `MathReflection.cpp`
 * for the constructor fix this depends on) -- numerically the same as `moho::MultQuadVec` against `(0,0,1)` would give.
 */
moho::math::Vector3f CAiTransportImpl::TransportGetAttachFacing(
  Unit* const unit
) const
{
  const SAiReservedTransportBone* const reserved = GetReservedBone(unit);
  if (!reserved || !mUnit) {
    return moho::math::Vector3f(0.0f, 0.0f, 0.0f);
  }

  const VTransform localBone = mUnit->GetBoneLocalTransform(static_cast<int>(reserved->transportBoneIndex));
  const moho::VAxes3 localBoneAxes(localBone.orient_);
  moho::math::Vector3f localForward = localBoneAxes.vZ;
  localForward.y = 0.0f;
  const moho::math::Quaternionf unitOrientation = mUnit->GetTransform().orient_;
  moho::math::Vector3f worldForward{};
  MultQuadVec(&worldForward, &localForward, &unitOrientation);
  // NormalizeVectorInto into the return slot -- zero only when the length is
  // not positive, no 1e-6 squared-length threshold.
  moho::math::Vector3f facing{};
  (void)NormalizeVectorInto(&facing, worldForward);
  return facing;
}

moho::math::Vector3f CAiTransportImpl::TransportGetPickupFacing() const
{
  return mPickupFacing;
}

void CAiTransportImpl::TransportAddToStorage(
  Unit* const unit
)
{
  if (!unit || !mUnit) {
    return;
  }

  unit->RunScript("OnAddToStorage", mUnit);
  TransportClearReservation(unit);

  SEntAttachInfo attachInfo(static_cast<Entity*>(mUnit), -1, -1, VTransform());
  (void)unit->AttachTo(attachInfo);
  unit->TransportedByRef.ResetFromObject(mUnit);
  (void)mStoredUnits.Add(unit);
}

void CAiTransportImpl::TransportRemoveFromStorage(
  Unit* const unit,
  VTransform& outTransform
)
{
  if (!mUnit) {
    outTransform = VTransform{};
    return;
  }

  outTransform = mUnit->GetTransform();
  if (!unit) {
    return;
  }

  unit->RunScript("OnRemoveFromStorage", mUnit);
  unit->TransportedByRef.ResetFromObject(nullptr);
  (void)unit->DetachFrom(static_cast<Entity*>(mUnit), false);
  (void)mStoredUnits.Remove(unit);

  const fa::vector<SAttachPoint>* launchPoints = &mLaunchAttachPoints;
  if (launchPoints->empty()) {
    launchPoints = &mGenericAttachPoints;
  }
  if (launchPoints->empty()) {
    return;
  }

  const int count = static_cast<int>(launchPoints->size());
  if (count <= 0) {
    return;
  }

  mLaunchAttachIndex = (mLaunchAttachIndex + 1) % count;
  const SAttachPoint& point = (*launchPoints)[static_cast<std::size_t>(mLaunchAttachIndex)];
  outTransform = mUnit->GetBoneWorldTransform(static_cast<int>(point.index));
}

EntitySetTemplate<Unit> CAiTransportImpl::TransportGetStoredUnits() const
{
  return mStoredUnits;
}

bool CAiTransportImpl::TransportIsStoredUnit(
  Unit* const unit
) const
{
  return mStoredUnits.Contains(unit);
}

bool CAiTransportImpl::TransportHasAvailableStorage() const
{
  if (!mUnit || !mUnit->GetBlueprint()) {
    return false;
  }

  const int reservedCount = static_cast<int>(mUnitSet80.Size());
  const int currentStoredCount = static_cast<int>(mStoredUnits.Size());
  return (currentStoredCount + reservedCount) < mUnit->GetBlueprint()->Transport.StorageSlots;
}

int CAiTransportImpl::TransportReserveStorage(
  Unit* const unit,
  moho::math::Vector3f& outPos,
  moho::math::Vector3f& outFacing,
  float& outDropDist
)
{
  const int previousOverflow = mGenericOverflow;
  if (!unit || !mUnit || mGenericAttachPoints.empty()) {
    outPos = moho::math::Vector3f(0.0f, 0.0f, 0.0f);
    outFacing = moho::math::Vector3f(0.0f, 0.0f, 0.0f);
    outDropDist = 0.0f;
    return previousOverflow;
  }

  (void)mUnitSet80.Add(unit);
  const std::size_t index = static_cast<std::size_t>(mNextGeneric) % mGenericAttachPoints.size();
  const SAttachPoint& point = mGenericAttachPoints[index];
  const VTransform world = mUnit->GetBoneWorldTransform(static_cast<int>(point.index));
  outPos = world.pos_;
  outFacing = moho::QuatForwardAxis(world.orient_);
  outDropDist = world.pos_.y - mUnit->GetPosition().y;

  const int count = static_cast<int>(mGenericAttachPoints.size());
  if (count > 0) {
    mNextGeneric = (mNextGeneric + 1) % count;
    if (mNextGeneric == 0) {
      mGenericOverflow = (previousOverflow + 3) % 50;
    }
  }

  return previousOverflow;
}

void CAiTransportImpl::TransportClearReservation(
  Unit* const unit
)
{
  (void)mUnitSet80.Remove(unit);
}

void CAiTransportImpl::TransportResetReservation()
{
  mNextGeneric = 0;
  mLaunchAttachIndex = 0;
  mGenericOverflow = 0;
}

void CAiTransportImpl::TranspotSetTeleportDest(
  Unit* const beaconUnit
)
{
  if (beaconUnit && mUnit) {
    LuaPlus::LuaState* const state = mUnit->mLuaObj.GetActiveState();
    if (state) {
      const LuaPlus::LuaObject destination =
        moho::SCR_ToLua<moho::math::Vector3<float>>(state, beaconUnit->GetPosition());
      (void)mUnit->RunScript("OnSetTeleportDest", destination);
    }
  }

  mTeleportBeacon.ResetFromObject(beaconUnit);
}

moho::math::Vector3f CAiTransportImpl::TransportGetTeleportDest() const
{
  Unit* const beacon = mTeleportBeacon.GetObjectPtr();
  if (!beacon || beacon->IsDead() || beacon->DestroyQueued()) {
    return moho::math::Vector3f(0.0f, 0.0f, 0.0f);
  }

  return beacon->GetPosition();
}

Unit* CAiTransportImpl::TransportGetTeleportBeacon() const
{
  return mTeleportBeacon.GetObjectPtr();
}

bool CAiTransportImpl::TransportIsTeleportBeaconReady() const
{
  Unit* const beacon = mTeleportBeacon.GetObjectPtr();
  if (!beacon) {
    return false;
  }
  if (beacon->IsDead() || beacon->DestroyQueued()) {
    return false;
  }
  // Tail-jumps to Unit::IsIdleState, the command-queue test, not the
  // navigator's.
  return beacon->IsIdleState();
}

namespace moho
{
  struct CAiTransportImplConstruct : scfa::SerConstructHelper<CAiTransportImpl>
  {};
} // namespace moho

namespace
{
  moho::CAiTransportImplConstruct gCAiTransportImplConstruct;
} // namespace

namespace moho
{
  struct CAiTransportImplSerializer : scfa::SerSaveLoadHelper<CAiTransportImpl>
  {};
} // namespace moho

namespace
{
  moho::CAiTransportImplSerializer gCAiTransportImplSerializer;
} // namespace

namespace moho
{
  struct STransportPickUpInfoSerializer : scfa::SerSaveLoadHelper<STransportPickUpInfo>
  {};
} // namespace moho

namespace
{
  moho::STransportPickUpInfoSerializer gSTransportPickUpInfoSerializer;
} // namespace
