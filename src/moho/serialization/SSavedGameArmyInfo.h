// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/String.h"

namespace moho
{
  /**
   * Address evidence:
   * - typeinfo size init (size 0x1C)
   *
   * One saved-army label row serialized into saved-game header payload.
   */
  struct SSavedGameArmyInfo
  {
    /**
     * Saves this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<SSavedGameArmyInfo>::Serialize`.
     */
    void MemberSerialize(scfa::WriteArchive* archive);

    /**
     * Loads this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<SSavedGameArmyInfo>::Deserialize`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    static scfa::RType* sType;

    [[nodiscard]] static scfa::RType* StaticGetClass();

    fa::string mPlayerName;
  };

  class SSavedGameArmyInfoTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };
} // namespace moho
