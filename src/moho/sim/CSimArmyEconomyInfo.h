// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/containers/TDatList.h"
#include "platform/NanSign.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class CEconStorage;
  class Sim;
  enum EEconResource : std::int32_t;
  using IntrusiveNode = TDatListItem<void, void>;

  struct SEconPair
  {
    float ENERGY;
    float MASS;
  };

  struct SEconStoragePair
  {
    std::uint64_t ENERGY;
    std::uint64_t MASS;
  };

  struct SEconTotals
  {
    SEconPair mStored;
    SEconPair mIncome;
    SEconPair mReclaimed;
    SEconPair mLastUseRequested;
    SEconPair mLastUseActual;
    SEconStoragePair mMaxStorage;

    /**
     * Reads the five `SEconPair` lanes via reflected `SEconValue` type data,
     * then reads max-storage `ENERGY`/`MASS` u64 lanes through `ReadUInt64`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes the five SEconPair resource lanes via the reflected SEconValue serializer, then emits the u64 energy/mass
     * max-storage fields through the archive's WriteUInt64 virtual slot.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Returns the max-storage lane (`ENERGY`/`MASS`) selected by one
     * `EEconResource` enum value as a floating-point scalar.
     */
    [[nodiscard]] double MaxStorageOf(EEconResource resource) const noexcept;
  };

  // The per-army economy object itself is `moho::CEconomy` (moho/sim/CEconomy.h):
  // `CArmyImpl` allocates one and `GetEconomy()` returns it. This header used to
  // carry a second, field-for-field copy of it named `CSimArmyEconomyInfo`.
} // namespace moho

// What a sum, a file or a message takes of it is turned word by word (platform/NanSign.h).
template <>
inline constexpr bool platform::kFloatsAlone<moho::SEconPair> = true;
