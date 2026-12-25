// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/PropSerializer.h"

#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "moho/entity/Prop.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  template <typename T>
  [[nodiscard]] scfa::RType* ResolveSerializerType(
    scfa::RType*& cache
  )
  {
    if (cache == nullptr) {
      cache = scfa::LookupRType(typeid(T));
    }
    SCFA_ASSERT(cache != nullptr);
    return cache;
  }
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
   * Inlined into `scfa::SerSaveLoadHelper<SPropPriorityInfo>::Deserialize`.
   */
  void SPropPriorityInfo::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (archive == nullptr) {
      return;
    }

    archive->ReadInt(&mPriority);
    archive->ReadInt(&mBoundedTick);
  }

  /**
   * Inlined into `scfa::SerSaveLoadHelper<SPropPriorityInfo>::Serialize`.
   */
  void SPropPriorityInfo::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (archive == nullptr) {
      return;
    }

    archive->WriteInt(mPriority);
    archive->WriteInt(mBoundedTick);
  }
} // namespace moho

namespace moho
{
  struct SPropPriorityInfoSerializer : scfa::SerSaveLoadHelper<SPropPriorityInfo>
  {};
} // namespace moho

namespace
{
  moho::SPropPriorityInfoSerializer gSPropPriorityInfoSerializer;
} // namespace
