// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/misc/CEconomyEvent.h"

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
  class CEconomy;

  class CEconStorage
  {
  public:
    CEconStorage() = default;

    /**
     * Binds one economy owner pointer, copies amount lanes, and applies this
     * storage lane into economy max-storage totals.
     */
    CEconStorage(const SEconValue& amount, CEconomy* economy);

    /**
     * Takes this storage's contribution back out of its economy's max storage.
     * Inlined at every delete (`Unit`'s storage replacement).
     */
    ~CEconStorage();

    /**
     * Removes previous amount contribution, copies new amount lanes, then
     * reapplies contribution to economy max-storage totals.
     */
    void ChangeAmt(const SEconValue& amount);

    /**
     * Allocates one `CEconStorage`, zero-initializes owner/value lanes, and
     * publishes the object as an unowned construct result.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Applies this storage lane as a signed delta (`direction` is typically
     * `+1` or `-1`) into owning economy max-storage counters.
     */
    void Chng(std::int32_t direction);

    /**
     * Deserializes referenced economy owner pointer, then reads one reflected
     * `SEconValue` payload lane.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes referenced economy owner as an unowned pointer, then writes
     * one reflected `SEconValue` payload lane.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    static scfa::RType* sType;

    CEconomy* mEconomy;
    SEconValue mAmt;
  };
} // namespace moho
