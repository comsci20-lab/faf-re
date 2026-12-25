// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/render/camera/VTransform.h"

namespace scfa
{
  class RType;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  /**
   * The rolling 25-tick transform ring an entity keeps once
   * `Entity::InitPositionHistory` allocates it; `Entity:: AdvanceCoords`
   * records into it and `Entity::GetPositionHistory` reads it back. Reflected
   * as `PositionHistory` (`PositionHistoryTypeInfo::Init`).
   *
   * The default constructor is implicit: MSVC emits it inline as the
   * `eh vector constructor iterator` over `VTransform::VTransform` plus
   * `cursor = 0`, and the copy constructor as the vector copy iterator over
   * `VTransform`'s copy constructor.
   */
  struct PositionHistory
  {
    static constexpr std::int32_t kSampleCount = 25;

    inline static scfa::RType* sType = nullptr;

    VTransform samples[kSampleCount];
    std::int32_t cursor = 0;

    /**
     * Deserializes 25 sampled transforms and the active cursor index.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes 25 sampled transforms and the active cursor index.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };
} // namespace moho
