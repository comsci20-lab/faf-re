// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <cstdlib>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/resource/RResId.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
} // namespace

namespace moho
{
  /**
   * Inlined into `scfa::SerSaveLoadHelper<RResId>::Deserialize`.
   */
  void RResId::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->ReadString(&name);
  }

  /**
   * Inlined into `scfa::SerSaveLoadHelper<RResId>::Serialize`.
   */
  void RResId::MemberSerialize(
    scfa::WriteArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->WriteString(&name);
  }
} // namespace moho

namespace moho
{
  struct RResIdSerializer : scfa::SerSaveLoadHelper<RResId>
  {};
} // namespace moho

namespace
{
  moho::RResIdSerializer gRResIdSerializer;
} // namespace
