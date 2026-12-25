// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/WeakPtr.h"

namespace moho
{
  class Entity;

  /**
   * One blacklist row containing an entity weak link and one integer payload.
   */
  struct SBlackListInfo
  {
    /**
     * Saves this object's members.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Loads this object's members.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    static scfa::RType* sType;
    [[nodiscard]] static scfa::RType* StaticGetClass();

    WeakPtr<Entity> mEntity;
    std::int32_t mValue;
  };
} // namespace moho
