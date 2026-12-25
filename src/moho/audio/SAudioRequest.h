// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
  class RRef;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class CSndParams;
  class HSound;
  enum ELayer : std::int32_t;

  enum class EAudioRequestType : std::int32_t
  {
    EntitySound = 0,
    StartLoop = 1,
    StopLoop = 2,
  };

  /**
   * Sound request payload consumed by user-side audio.
   *
   * Holds the world-space position, the sim layer, the 2D/3D sound parameter
   * pointer, an optional loop-handle pointer and the request opcode (0/1/2).
   */
  struct SAudioRequest
  {
    inline static scfa::RType* sType = nullptr;

    moho::math::Vector3f position;
    ELayer layer;
    CSndParams* params;
    HSound* sound;
    EAudioRequestType requestType;

    /**
     * Loads request position/layer and tracked pointer lanes.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Stores request position/layer and tracked pointer lanes.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };
} // namespace moho
