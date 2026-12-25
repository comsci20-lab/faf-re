// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  struct SPhysConstants
  {
    /**
     * Initializes gravity constants to `(0.0f, -4.9f, 0.0f)`.
     */
    SPhysConstants() noexcept;

    /**
     * Loads the reflected `mGravity` vector.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves the reflected `mGravity` vector.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    static scfa::RType* sType;

    moho::math::Vector3f mGravity;
  };
} // namespace moho
