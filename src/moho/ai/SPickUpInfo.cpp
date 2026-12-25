// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/SPickUpInfo.h"

#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/unit/core/Unit.h"

namespace
{

} // namespace

namespace moho
{
  scfa::RType* SPickUpInfo::sType = nullptr;

  /**
   * Links `mUnit` at the head of `unit`'s weak chain and stores the squared
   * distance.
   */
  SPickUpInfo::SPickUpInfo(
    Unit* const unit,
    const float distanceSquared
  ) noexcept
    : mUnit(unit)
    , mDistanceSq(distanceSquared)
  {}

  Unit* SPickUpInfo::GetUnit() const noexcept
  {
    return mUnit.GetObjectPtr();
  }

  /**
   * Deserializes one pickup entry by reading weak-unit lane then distance.
   */
  void SPickUpInfo::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    scfa::RType* const weakUnitType = scfa::RTypeOf<moho::WeakPtr<moho::Unit>>();
    SCFA_ASSERT(weakUnitType != nullptr);

    const scfa::RRef ownerRef{};
    if (weakUnitType) {
      archive->Read(weakUnitType, &mUnit, ownerRef);
    }
    archive->ReadFloat(&mDistanceSq);
  }

  /**
   * Serializes one pickup entry by writing weak-unit lane then distance.
   */
  void SPickUpInfo::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    scfa::RType* const weakUnitType = scfa::RTypeOf<moho::WeakPtr<moho::Unit>>();
    SCFA_ASSERT(weakUnitType != nullptr);

    const scfa::RRef ownerRef{};
    if (weakUnitType) {
      archive->Write(weakUnitType, &mUnit, ownerRef);
    }
    archive->WriteFloat(mDistanceSq);
  }

} // namespace moho

namespace scfa
{
} // namespace scfa

namespace moho
{
  struct SPickUpInfoSerializer : scfa::SerSaveLoadHelper<SPickUpInfo>
  {};
} // namespace moho

namespace
{
  moho::SPickUpInfoSerializer gSPickUpInfoSerializer;
} // namespace
