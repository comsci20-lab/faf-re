// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include "moho/audio/SParamKey.h"
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Inlined into `scfa::SerSaveLoadHelper<SParamKey>::Deserialize`.
   */
  void SParamKey::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (archive == nullptr) {
      return;
    }

    archive->ReadString(&mCueName);
    archive->ReadString(&mBankName);
    archive->ReadString(&mLodCutoffVariableName);
    archive->ReadString(&mRpcLoopVariableName);
  }

  /**
   * Inlined into `scfa::SerSaveLoadHelper<SParamKey>::Serialize`.
   */
  void SParamKey::MemberSerialize(
    scfa::WriteArchive* const archive
  )
  {
    if (archive == nullptr) {
      return;
    }

    archive->WriteString(&mCueName);
    archive->WriteString(&mBankName);
    archive->WriteString(&mLodCutoffVariableName);
    archive->WriteString(&mRpcLoopVariableName);
  }
} // namespace moho

namespace moho
{
  struct SParamKeySerializer : scfa::SerSaveLoadHelper<SParamKey>
  {};
} // namespace moho

namespace
{
  moho::SParamKeySerializer gSParamKeySerializer;
} // namespace
