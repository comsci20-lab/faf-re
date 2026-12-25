// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "legacy/containers/String.h"

namespace scfa
{
  class RType;
}

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  /**
   * Hash key used by the sound-parameter cache lane.
   */
  struct SParamKey
  {
    /**
     * Saves this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<SParamKey>::Serialize`.
     */
    void MemberSerialize(scfa::WriteArchive* archive);

    /**
     * Loads this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<SParamKey>::Deserialize`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    inline static scfa::RType* sType = nullptr;

    fa::string mCueName;
    fa::string mBankName;
    fa::string mLodCutoffVariableName;
    fa::string mRpcLoopVariableName;
  };
} // namespace moho
