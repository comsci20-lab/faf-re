// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/PartSlab.h"
#include <cstddef>
#include <cstdint>

#include "scfa/core/utils/SharedPtrUtils.h"
#include "moho/entity/EntityPositionWatchEntry.h"

namespace scfa
{
  class ReadArchive;
  class RType;
  class WriteArchive;
} // namespace scfa

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
} // namespace scfa

namespace moho
{
  class CIntelGrid;

  /**
   * concrete viz handle used by Entity intel proximity updates.
   *
   * Constructor/layout evidence:
   */
  class CIntelPosHandle : public EntityPositionWatchEntry
  {
  public:
    SCFA_PART_SLAB_ALLOCATED // Added in our engine implementation, sim_UnitParts
      [[nodiscard]] static scfa::RType* StaticGetClass();

    static scfa::RType* sType;

    /**
     * Initializes intel-position handle state and retains one shared reference
     * to the bound intel-grid owner.
     */
    CIntelPosHandle(std::uint32_t radius, const std::shared_ptr<CIntelGrid>& intelGrid);

    /**
     * Removes active circle coverage from the bound grid and releases the
     * retained grid shared-pointer reference.
     */
    ~CIntelPosHandle();

    /**
     * Rebuilds grid coverage at a new world position when the value differs
     * from the cached position.
     */
    void Update(const moho::math::Vector3f& pos);

    /**
     * Updates stored world position and refreshes grid coverage when movement
     * exceeds threshold or periodic refresh timeout is reached.
     */
    std::int32_t UpdatePos(std::int32_t curTick, const moho::math::Vector3f& newPos);

    /**
     * Rebuilds active grid coverage when the requested radius differs from the
     * current one, preserving the existing world position.
     */
    void ChangeRadius(std::int32_t newRadius);

    /**
     * Builds a new `CIntelPosHandle` for an archive load and hands it back unowned; its
     * members are loaded over it afterwards.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Deserializes base position-watch fields (`mLastPos`, `mRadius`,
     * `mEnabled`, `mGrid`, `mLastTickUpdated`) from archive payload.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes base position-watch fields (`mLastPos`, `mRadius`, `mEnabled`,
     * `mGrid`, `mLastTickUpdated`) into archive payload.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Adds this handle's circular coverage into the bound intel grid.
     */
    void AddViz() override;

    /**
     * Removes this handle's circular coverage from the bound intel grid
     * immediately.
     */
    void SubViz() override;

    /**
     * Runs non-virtual destructor body and conditionally frees the object
     * allocation when `shouldDelete & 1` is set.
     */
    void Destroy(int shouldDelete) override;

    std::shared_ptr<CIntelGrid> mGrid; // px, pi
  };

} // namespace moho
