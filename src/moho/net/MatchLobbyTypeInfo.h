// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CMatchLobbyTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs `CMatchLobby` reflection type-info and preregisters RTTI mapping.
     */
    CMatchLobbyTypeInfo();

    /**
     * Scalar deleting destructor thunk for CMatchLobbyTypeInfo.
     */
    ~CMatchLobbyTypeInfo() override;

    /**
     * Returns the reflection type label for CMatchLobby.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets CMatchLobby object size metadata, registers CScriptObject as reflection
     * base at offset 0, and finalizes type initialization.
     */
    void Init() override;
  };
} // namespace moho
