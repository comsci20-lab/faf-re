// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SPhysConstantsSerializer.h"

#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/sim/SPhysConstants.h"
#include "moho/sim/SPhysConstantsTypeInfo.h"

namespace
{
} // namespace

namespace moho
{
  scfa::RType* SPhysConstants::sType = nullptr;

  void SPhysConstants::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    const scfa::RRef nullOwner{};
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &mGravity, nullOwner);
  }

  void SPhysConstants::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    const scfa::RRef nullOwner{};
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &mGravity, nullOwner);
  }
} // namespace moho

namespace
{
  moho::SPhysConstantsSerializer gSPhysConstantsSerializer;
} // namespace
