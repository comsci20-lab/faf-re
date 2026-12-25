// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/WeakPtr.h"

namespace moho
{
  class CUnitCommand;
  class Unit;

  /**
   * One reserved-build entry containing a weak unit lane and a weak command lane.
   */
  struct SBuildReserveInfo
  {
    static scfa::RType* sType;
    [[nodiscard]] static scfa::RType* StaticGetClass();

    /**
     * Loads weak `Unit` and weak `CUnitCommand` payload lanes from archive storage.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves weak `Unit` and weak `CUnitCommand` payload lanes to archive storage.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    WeakPtr<Unit> mUnit;
    WeakPtr<CUnitCommand> mCom;
  };
} // namespace moho
