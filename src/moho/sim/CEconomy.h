// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <memory>
#include "moho/misc/CEconomyEvent.h"
#include "moho/sim/CSimArmyEconomyInfo.h"

namespace scfa
{
  class ReadArchive;
  class RRef;
  class RType;
  class SerConstructResult;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class CArmyStats;
  class CEconStorage;
  class Sim;

  class CEconomy;

  /**
   * Runs one army's per-tick economy: pools outstanding consumption demand, serves it from stored plus banked
   * production at a ratio bounded by the scarcer resource, publishes `mIncome`/`mLastUse*`.
   */
  void ProcessArmyEconomy(CEconomy& economy);

  /**
   * Added in our engine implementation (`sim_FastEconStats`): drops the cached `Economy_*` stat items of `stats`, which
   * `~CArmyStats` is destroying.
   */
  void ForgetCachedEconomyStats(const CArmyStats& stats) noexcept;

  /**
   * Runtime economy state serialized on army save/load lanes.
   *
   * The destructor is implicit: `mConsumptionData` unlinks, then
   * `mExtraStorage` deletes its storage (taking it back out of max storage).
   */
  class CEconomy
  {
  public:
    /**
     * An empty economy for an archive load: no sim, index -1, zeroed resources,
     * sharing on.
     */
    CEconomy();

    /**
     * Initializes one army economy state, creates its max-storage lane, and
     * seeds stored energy/mass from the initial economy convars.
     */
    CEconomy(Sim* sim, std::int32_t armyIndex);

    /**
     * Builds an empty economy for an archive load and hands it back unowned;
     * its members are loaded over it afterwards.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Serializes Sim owner, index/value lanes, totals, storage pointer ownership,
     * sharing flag, then emits the intrusive CEconRequest chain terminator.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Deserializes Sim owner, index/value lanes, totals, owned extra-storage
     * pointer, sharing flag, and request list lanes from archive input.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes economy-request intrusive-list pointers in reverse link order and
     * appends one null pointer terminator.
     */
    void SerializeRequests(scfa::WriteArchive* archive) const;

    /**
     * Reads CEconRequest intrusive nodes from archive and relinks each request
     * into `mConsumptionData` until a null pointer terminator is read.
     */
    void DeserializeRequests(scfa::ReadArchive* archive);

  public:
    static scfa::RType* sType;

    Sim* mSim;
    std::int32_t mIndex;
    SEconValue mResources;
    SEconValue mPendingResources;
    SEconTotals mTotals;
    std::unique_ptr<CEconStorage> mExtraStorage;
    std::uint8_t mResourceSharing;
    TDatListItem<void, void> mConsumptionData;
  };

  /**
   * Constructs/preregisters RTTI metadata for `SEconValue`.
   */
  [[nodiscard]] scfa::RType* preregister_SEconValueTypeInfo();

  /**
   * Constructs/preregisters RTTI metadata for `SEconTotals`.
   */
  [[nodiscard]] scfa::RType* preregister_SEconTotalsTypeInfo();

} // namespace moho
