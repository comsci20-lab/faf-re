// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/Vector.h"
#include "moho/misc/WeakPtr.h"

namespace scfa
{
  class RType;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Unit;

  /**
   * Transport attach-slot reservation payload.
   */
  struct SAiReservedTransportBone
  {
    static scfa::RType* sType;

    SAiReservedTransportBone() = default;

    /**
     * The copy constructor: copies both bone indices, links `reservedUnit` into the owner chain `other.reservedUnit`
     * sits in, and copy-constructs `reservedBones`.
     */
    SAiReservedTransportBone(const SAiReservedTransportBone& other);

    /**
     * Loads transport/attach indices, reserved unit weak link, and reserved
     * attach-bone list from one archive payload.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves transport/attach indices, reserved unit weak link, and reserved
     * attach-bone list into one archive payload.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Copies the transport/attach bone indices directly, relinks the `reservedUnit` weak-pointer node onto the source's
     * owner-chain slot (unlinking it from its previous owner chain first when the slot differs).
     */
    SAiReservedTransportBone& operator=(const SAiReservedTransportBone& other);

    std::uint32_t transportBoneIndex;
    std::uint32_t attachBoneIndex;
    WeakPtr<Unit> reservedUnit;
    fa::vector<int> reservedBones;
  };

  /**
   * The implicit destructor: `reservedBones`' `_Tidy` frees the block and nulls
   * its lanes, then `~WeakPtr<Unit>` walks the owner chain to this node and
   * unlinks it. Eleven callers -- every erase, tidy and range destroy of the
   * vector that holds one.
   */
} // namespace moho
