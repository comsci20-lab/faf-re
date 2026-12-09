// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "gpg/core/reflection/Reflection.h"

namespace moho
{
  /**
   * VFTABLE: 0x00E3ED88
   * COL: 0x00E97078
   */
  class CMatchLobbyTypeInfo : public gpg::RType
  {
  public:
    /**
     * Address: 0x007C0820 (FUN_007C0820, Moho::CLobbyTypeInfo::CLobbyTypeInfo)
     *
     * What it does:
     * Constructs `CMatchLobby` reflection type-info and preregisters RTTI mapping.
     */
    CMatchLobbyTypeInfo();

    /**
     * Address: 0x007C08C0 (FUN_007C08C0, Moho::CLobbyTypeInfo::dtr)
     *
     * What it does:
     * Scalar deleting destructor thunk for CMatchLobbyTypeInfo.
     */
    ~CMatchLobbyTypeInfo() override;

    /**
     * Address: 0x007C08B0 (FUN_007C08B0, Moho::CLobbyTypeInfo::GetName)
     *
     * What it does:
     * Returns the reflection type label for CMatchLobby.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Address: 0x007C0880 (FUN_007C0880, Moho::CLobbyTypeInfo::Init)
     *
     * What it does:
     * Sets CMatchLobby object size metadata, registers CScriptObject as reflection
     * base at offset 0, and finalizes type initialization.
     */
    void Init() override;
  };

  SCFA_LAYOUT_ASSERT(sizeof(CMatchLobbyTypeInfo) == 0x64, "CLobbyTypeInfo size must be 0x64");
} // namespace moho
