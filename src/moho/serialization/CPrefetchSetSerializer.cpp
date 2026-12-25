// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include "scfa/core/utils/Global.h"
#include "moho/serialization/CPrefetchSet.h"
#include "moho/serialization/PrefetchHandleBaseVectorReflection.h"
#include "scfa/core/reflection/Reflection.h"

namespace moho
{
} // namespace moho

namespace
{
} // namespace

namespace moho
{
  /**
   * Inlined into `scfa::SerSaveLoadHelper<CPrefetchSet>::Deserialize`.
   */
  void CPrefetchSet::MemberDeserialize(
    scfa::ReadArchive* const archive,
    const int,
    const scfa::RRef& ownerRef
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->Read(scfa::ResolvePrefetchHandleBaseVectorType(), this, ownerRef);
  }

  /**
   * Inlined into `scfa::SerSaveLoadHelper<CPrefetchSet>::Serialize`.
   */
  void CPrefetchSet::MemberSerialize(
    scfa::WriteArchive* const archive,
    const int,
    const scfa::RRef& ownerRef
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->Write(scfa::ResolvePrefetchHandleBaseVectorType(), this, ownerRef);
  }
} // namespace moho

namespace moho
{
  struct CPrefetchSetSerializer : scfa::SerSaveLoadHelper<CPrefetchSet>
  {};
} // namespace moho

namespace
{
  moho::CPrefetchSetSerializer gCPrefetchSetSerializer;
} // namespace
