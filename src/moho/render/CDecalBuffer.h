// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "legacy/containers/Map.h"
#include "legacy/containers/Set.h"
#include <cstddef>
#include <cstdint>

#include "legacy/containers/Vector.h"
#include "moho/render/CDecalTypes.h"
#include "moho/sim/IdPool.h"
#include "moho/math/Vector2.h"

namespace scfa
{
  class RType;
  class ReadArchive;
} // namespace scfa

namespace moho
{
  class Sim;
  class CArmyImpl;
  class CDecalHandle;

  class CDecalHandle;

  /**
   * The start-tick bucket table:
   * `std::map<unsigned, std::set<CDecalHandle*>>`.
   */
  using CDecalBucketSet = fa::set<CDecalHandle*>;
  using CDecalStartTickMapStorage = fa::map<std::uint32_t, CDecalBucketSet>;

  class CDecalBuffer
  {
  public:
    /**
     * Saves this object's members.
     */
    void MemberSerialize(scfa::WriteArchive* ar) const;

    /**
     * Loads this object's members.
     */
    void MemberDeserialize(scfa::ReadArchive* ar);

    static scfa::RType* sType;

    /**
     * Returns cached reflection descriptor for `CDecalBuffer`.
     */
    [[nodiscard]]
    static scfa::RType* StaticGetClass();

  public:
    /**
     * Initializes decal runtime storage (id pool, handle list, start-tick buckets).
     */
    CDecalBuffer();

    /**
     * Initializes decal runtime storage bound to a Sim owner.
     */
    explicit CDecalBuffer(Sim* sim);

    /**
     * Destroys live decal handles and releases container backing storage.
     */
    ~CDecalBuffer();

    /**
     * Advances decal lifetime queues and performs per-tick decal cleanup.
     */
    void CleanupTick();

    /**
     * Creates one script-visible decal handle, links it into active tracking,
     * and initializes per-army visibility flags for the new decal.
     */
    [[nodiscard]]
    CDecalHandle* CreateHandle(const SDecalInfo& info);

    /**
     * Load counterpart of `WriteDecalHandles`: reads owned `CDecalHandle` pointers until the null sentinel, tail-links
     * each one into the intrusive handle list, and - gated on a non-zero start tick.
     */
    void ReadDecalHandles(scfa::ReadArchive* ar);

    /**
     * Removes one handle from active tracking, queues object-id retirement, and deletes the handle.
     */
    void DestroyHandle(CDecalHandle* handle);

    /**
     * Swaps runtime storage pointers for both decal publish vectors:
     * visible decals and pending hide object-id lanes.
     */
    void SwapVectors(fa::vector<SDecalInfo>* addDecals, fa::vector<std::uint32_t>* removeDecals);

  private:
    /**
     * Delegates one recycle-window tick to `IdPool::Update`.
     */
    void AdvanceIdPoolWindow();

    /**
     * Tests whether an observer army may currently detect a decal owned by `sourceArmy`.
     */
    [[nodiscard]]
    bool IsDecalVisibleForArmy(const CArmyImpl* sourceArmy, const SDecalInfo& info, CArmyImpl* observerArmy) const;

    /**
     * Computes world-space XZ AABB bounds for a rotated decal quad.
     *
     * It calls the C library's sinf and cosf, which `tests/linux/libm_allowlist.txt` allows by the name of the
     * function. Never inlined, so that they stay in this one, whatever a profile makes the compiler do.
     */
    [[gnu::noinline]] static void
    ProjectDecalToBoundsXZ(const SDecalInfo& info, moho::math::Vector2f& outMax, moho::math::Vector2f& outMin);

  public:
    Sim* mSim;
    IdPool mPool;
    CDecalHandleList mHandleListHead;
    CDecalStartTickMapStorage mStartTickBuckets;
    fa::vector<SDecalInfo> mVisibleDecals;
    fa::vector<std::uint32_t> mPendingHideObjectIds;
    std::uint32_t mPendingHideObjectIdsAux;
#if SCFA_ARCH_64BIT
    /// Added in our engine implementation (sim_DecalSettledSkip): the decals `CleanupTick` still visits, in
    /// handle-list order. A decal leaves it once its flags hold every bit a visit could set (`mSettledMask`), or it is
    /// a splat whose first ticks are over, and its focus state is what a visit would leave; then a visit changes
    /// nothing until the alliances, the army list or the focus army change, which puts every decal back
    /// (`mActiveValid`).
    CDecalActiveList mActiveHead;
    std::uint32_t mSettledMask = 0;
    std::int32_t mSettledFocus = -2;
    std::size_t mSettledArmies = 0;
    bool mActiveValid = false;
#endif
  };

  /// Added in our engine implementation: see `CDecalBuffer::mActiveHead`
  /// (64-bit).
  extern bool sim_DecalSettledSkip;
} // namespace moho
