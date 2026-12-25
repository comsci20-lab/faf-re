// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/containers/SCoordsVec2.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  /**
   * 12-byte structure holding a coordinate position plus a mass value.
   * Serialized as: SCoordsVec2 (position) + float (mVal).
   */
  struct SMassInfo
  {
    SCoordsVec2 mPosition{}; // 8 bytes
    float mVal = 0.0f;

    /**
     * Reads the SCoordsVec2 position and float value from archive.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes the SCoordsVec2 position and float value to archive.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };
} // namespace moho
