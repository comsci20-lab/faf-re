// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace scfa
{
  struct MD5Context;
  class RType;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  /**
   * Binary-facing MT19937 state used by sim/gameplay random streams.
   */
  class CMersenneTwister
  {
  public:
    static scfa::RType* sType;

    static constexpr std::uint32_t kStateWordCount = 0x270; // 624
    using StateWords = std::uint32_t[kStateWordCount];

    StateWords state; // mState
    std::uint32_t k;  // mPos

    /**
     * Default-initializes storage; reflected/new-ref paths seed explicitly.
     */
    CMersenneTwister() = default;

    /**
     * Seeds the MT state from caller seed.
     */
    explicit CMersenneTwister(std::uint32_t seed) noexcept;

    /**
     * Seeds MT19937 state from a 32-bit seed and performs one immediate
     * shuffle pass so extraction starts from a twisted block.
     */
    void Seed(std::uint32_t seed) noexcept;

    /**
     * Twists the 624-word MT state block and resets extraction index.
     */
    void ShuffleState() noexcept;

    /**
     * Returns one tempered 32-bit MT sample, auto-shuffling when needed.
     */
    [[nodiscard]] std::uint32_t NextUInt32() noexcept;

    /**
     * Helper conversion used by gameplay paths to map MT output into `[0, 1)`
     * float range.
     */
    [[nodiscard]] static float ToUnitFloat(std::uint32_t value) noexcept;

    /**
     * Appends the 624-word MT state block to MD5 (excludes extraction index).
     */
    void Checksum(scfa::MD5Context& md5) const;

    /**
     * Reads the full MT state vector and the extraction position from archive.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes the full MT state vector and the extraction position to archive.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };
} // namespace moho
