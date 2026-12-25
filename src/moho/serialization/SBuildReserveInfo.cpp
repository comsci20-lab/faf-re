// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/SBuildReserveInfo.h"

#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "moho/unit/CUnitCommandWeakPtrReflection.h"
#include "moho/unit/core/UnitWeakPtrReflection.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  scfa::RType* gWeakPtrUnitType = nullptr;
  scfa::RType* gWeakPtrCUnitCommandType = nullptr;

  [[nodiscard]] scfa::RType* ResolveWeakPtrUnitType()
  {
    if (!gWeakPtrUnitType) {
      gWeakPtrUnitType = scfa::LookupRType(typeid(moho::WeakPtr<moho::Unit>));
      if (!gWeakPtrUnitType) {
        gWeakPtrUnitType = moho::register_WeakPtr_Unit_Type_00();
      }
    }

    SCFA_ASSERT(gWeakPtrUnitType != nullptr);
    return gWeakPtrUnitType;
  }

  [[nodiscard]] scfa::RType* ResolveWeakPtrCUnitCommandType()
  {
    if (!gWeakPtrCUnitCommandType) {
      gWeakPtrCUnitCommandType = scfa::LookupRType(typeid(moho::WeakPtr<moho::CUnitCommand>));
      if (!gWeakPtrCUnitCommandType) {
        gWeakPtrCUnitCommandType = moho::register_WeakPtr_CUnitCommand_Type_00();
      }
    }

    SCFA_ASSERT(gWeakPtrCUnitCommandType != nullptr);
    return gWeakPtrCUnitCommandType;
  }
} // namespace

namespace moho
{
  scfa::RType* SBuildReserveInfo::sType = nullptr;

  scfa::RType* SBuildReserveInfo::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(SBuildReserveInfo));
    }
    return sType;
  }

  void SBuildReserveInfo::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    scfa::RRef unitOwnerRef{};
    archive->Read(ResolveWeakPtrUnitType(), &mUnit, unitOwnerRef);

    scfa::RRef commandOwnerRef{};
    archive->Read(ResolveWeakPtrCUnitCommandType(), &mCom, commandOwnerRef);
  }

  void SBuildReserveInfo::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    scfa::RRef unitOwnerRef{};
    archive->Write(ResolveWeakPtrUnitType(), &mUnit, unitOwnerRef);

    scfa::RRef commandOwnerRef{};
    archive->Write(ResolveWeakPtrCUnitCommandType(), &mCom, commandOwnerRef);
  }
} // namespace moho

namespace moho
{
  struct SBuildReserveInfoSerializer : scfa::SerSaveLoadHelper<SBuildReserveInfo>
  {};
} // namespace moho

namespace
{
  moho::SBuildReserveInfoSerializer gSBuildReserveInfoSerializer;
} // namespace
