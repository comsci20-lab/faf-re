// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/entity/Entity.h"
#include "moho/serialization/SBlackListInfo.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
} // namespace

namespace moho
{
} // namespace moho

namespace
{
} // namespace

namespace moho
{
  /**
   * Loads the reflected `WeakPtr<Entity>` lane and the trailing integer payload.
   */
  void SBlackListInfo::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    const scfa::RRef nullOwner{};
    archive->Read(scfa::RTypeOf<moho::WeakPtr<moho::Entity>>(), &mEntity, nullOwner);
    archive->ReadInt(&mValue);
  }

  /**
   * Saves the reflected `WeakPtr<Entity>` lane and the trailing integer payload.
   */
  void SBlackListInfo::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    const scfa::RRef nullOwner{};
    archive->Write(scfa::RTypeOf<moho::WeakPtr<moho::Entity>>(), &mEntity, nullOwner);
    archive->WriteInt(mValue);
  }
} // namespace moho

namespace moho
{
  struct SBlackListInfoSerializer : scfa::SerSaveLoadHelper<SBlackListInfo>
  {};
} // namespace moho

namespace
{
  moho::SBlackListInfoSerializer gSBlackListInfoSerializer;
} // namespace
