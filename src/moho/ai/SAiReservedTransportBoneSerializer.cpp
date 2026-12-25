// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstdint>
#include <typeinfo>

#include "moho/ai/SAiReservedTransportBone.h"
#include "moho/unit/core/Unit.h"
#include "scfa/core/reflection/Reflection.h"

using namespace moho;

namespace
{

} // namespace

/**
 * Copies the transport/attach bone indices directly, relinks the `reservedUnit` weak-pointer node onto the source's
 * owner-chain slot, and assigns the nested `reservedBones` vector via its own `operator=`.
 */
SAiReservedTransportBone& SAiReservedTransportBone::operator=(
  const SAiReservedTransportBone& other
)
{
  transportBoneIndex = other.transportBoneIndex;
  attachBoneIndex = other.attachBoneIndex;

  reservedUnit = other.reservedUnit;

  reservedBones = other.reservedBones;
  return *this;
}

/**
 * Memberwise copy construction: both bone indices, the weak unit link (which links the new node into the same owner
 * chain) and the reserved-bones vector.
 */
SAiReservedTransportBone::SAiReservedTransportBone(
  const SAiReservedTransportBone& other
)
  : transportBoneIndex(other.transportBoneIndex)
  , attachBoneIndex(other.attachBoneIndex)
  , reservedUnit(other.reservedUnit)
  , reservedBones(other.reservedBones)
{}

/**
 * Loads transport/attach indices, reserved-unit weak link, and reserved
 * attach-bone list from one archive payload.
 */
void SAiReservedTransportBone::MemberDeserialize(
  scfa::ReadArchive* const archive
)
{
  if (!archive) {
    return;
  }

  archive->ReadUInt(&transportBoneIndex);
  archive->ReadUInt(&attachBoneIndex);

  const scfa::RRef ownerRef{};

  scfa::RType* const weakUnitType = scfa::RTypeOf<WeakPtr<Unit>>();
  SCFA_ASSERT(weakUnitType != nullptr);
  archive->Read(weakUnitType, &reservedUnit, ownerRef);

  scfa::RType* const intVectorType = scfa::RTypeOf<fa::vector<int>>();
  SCFA_ASSERT(intVectorType != nullptr);
  archive->Read(intVectorType, &reservedBones, ownerRef);
}

/**
 * Stores transport/attach indices, reserved-unit weak link, and reserved
 * attach-bone list into one archive payload.
 */
void SAiReservedTransportBone::MemberSerialize(
  scfa::WriteArchive* const archive
) const
{
  if (!archive) {
    return;
  }

  archive->WriteUInt(transportBoneIndex);
  archive->WriteUInt(attachBoneIndex);

  const scfa::RRef ownerRef{};

  scfa::RType* const weakUnitType = scfa::RTypeOf<WeakPtr<Unit>>();
  SCFA_ASSERT(weakUnitType != nullptr);
  archive->Write(weakUnitType, &reservedUnit, ownerRef);

  scfa::RType* const intVectorType = scfa::RTypeOf<fa::vector<int>>();
  SCFA_ASSERT(intVectorType != nullptr);
  archive->Write(intVectorType, &reservedBones, ownerRef);
}

namespace moho
{
  struct SAiReservedTransportBoneSerializer : scfa::SerSaveLoadHelper<SAiReservedTransportBone>
  {};
} // namespace moho

namespace
{
  moho::SAiReservedTransportBoneSerializer gSAiReservedTransportBoneSerializer;
} // namespace
