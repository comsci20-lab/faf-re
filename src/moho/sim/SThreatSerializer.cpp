// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SThreatSerializer.h"

#include <array>
#include <cstddef>
#include <cstdint>

#include "moho/sim/CInfluenceMap.h"

namespace moho
{
  /**
   * Reads one 14-float `SThreat` record from archive.
   */
  void SThreat::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (archive == nullptr) {
      return;
    }

    for (float* const field : Fields()) {
      archive->ReadFloat(field);
    }
  }

  /**
   * Writes one 14-float `SThreat` record to archive.
   */
  void SThreat::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (archive == nullptr) {
      return;
    }

    for (const float* const field : const_cast<SThreat*>(this)->Fields()) {
      archive->WriteFloat(*field);
    }
  }

  std::array<float*, 14> SThreat::Fields() noexcept
  {
    return {
      &overallInfluence,
      &influenceStructures,
      &influenceStructuresNotMex,
      &navalInfluence,
      &landInfluence,
      &airInfluence,
      &experimentalInfluence,
      &commanderInfluence,
      &artilleryInfluence,
      &antiAirInfluence,
      &antiSurfaceInfluence,
      &antiSubInfluence,
      &economyInfluence,
      &unknownInfluence,
    };
  }
} // namespace moho

namespace
{
  moho::SThreatSerializer gSThreatSerializer;
} // namespace
