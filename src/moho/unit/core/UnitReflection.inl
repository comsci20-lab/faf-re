// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Part of Unit.cpp, included there: unit data reflection and weapon info.

/**
 * Constructs/preregisters RTTI metadata for `SSTIUnitVariableData`.
 */
scfa::RType* preregister_SSTIUnitVariableDataTypeInfo()
{
  static SSTIUnitVariableDataTypeInfo typeInfo;
  scfa::PreRegisterRType(typeid(SSTIUnitVariableData), &typeInfo);
  return &typeInfo;
}
}

namespace
{
  struct UnitTypeInfoPreRegisterBootstrap
  {
    UnitTypeInfoPreRegisterBootstrap()
    {
      (void)moho::preregister_UnitWeaponInfoTypeInfo();
      (void)moho::preregister_SSTIUnitVariableDataTypeInfo();
    }
  };

  [[maybe_unused]] UnitTypeInfoPreRegisterBootstrap gUnitTypeInfoPreRegisterBootstrap;

} // namespace

/**
 * Initializes both category bitset lanes to empty inline storage and seeds
 * default layer/radius/UI range visual-id values.
 */
UnitWeaponInfo::UnitWeaponInfo()
  : mCat1()
  , mCat2()
  , mLayer(LAYER_None)
  , mMinRadius(0.0f)
  , mMaxRadius(10000.0f)
  , mEffectiveRadius(0.0f)
  , mUIMinRangeVisualId()
  , mUIMaxRangeVisualId()
{
  mCat1.ResetToEmpty(EntityCategoryHelper{});
  mCat2.ResetToEmpty(EntityCategoryHelper{});
  mUIMinRangeVisualId.tidy(false, 0U);
  mUIMaxRangeVisualId.tidy(false, 0U);
}

/**
 * Releases both UI visual-id strings and restores category bitset fastvector
 * lanes to their inline storage windows.
 */
UnitWeaponInfo::~UnitWeaponInfo()
{
  mUIMaxRangeVisualId.tidy(true, 0U);
  mUIMinRangeVisualId.tidy(true, 0U);
  mCat2.mBits.mWords.ResetStorageToInline();
  mCat1.mBits.mWords.ResetStorageToInline();
}

/**
 * Copy-constructs one `UnitWeaponInfo` from `other`. Each `EntityCategorySet` lane is cloned field-wise (mUniverse +
 * mBits.mFirstWordIndex header, then the variable word list via `FastVectorN2RebindAndCopy`).
 */
UnitWeaponInfo::UnitWeaponInfo(
  const UnitWeaponInfo& other
)
  : mCat1()
  , mCat2()
  , mLayer(other.mLayer)
  , mMinRadius(other.mMinRadius)
  , mMaxRadius(other.mMaxRadius)
  , mEffectiveRadius(other.mEffectiveRadius)
  , mUIMinRangeVisualId()
  , mUIMaxRangeVisualId()
{
  // --- mCat1: BVSet copy (mUniverse + mBits.mFirstWordIndex + mBits.mWords) ---
  mCat1.mUniverse = other.mCat1.mUniverse;
  mCat1.mBits.mFirstWordIndex = other.mCat1.mBits.mFirstWordIndex;
  (void)scfa::FastVectorN2RebindAndCopy<unsigned int>(&mCat1.mBits.mWords, &other.mCat1.mBits.mWords);

  // --- mCat2: BVSet copy (mUniverse + mBits.mFirstWordIndex + mBits.mWords) ---
  mCat2.mUniverse = other.mCat2.mUniverse;
  mCat2.mBits.mFirstWordIndex = other.mCat2.mBits.mFirstWordIndex;
  (void)scfa::FastVectorN2RebindAndCopy<unsigned int>(&mCat2.mBits.mWords, &other.mCat2.mBits.mWords);

  // --- UI range visual-id strings: inline-default then assign from source. ---
  mUIMinRangeVisualId.tidy(false, 0U);
  mUIMinRangeVisualId.assign(other.mUIMinRangeVisualId, 0U, ~0U);
  mUIMaxRangeVisualId.tidy(false, 0U);
  mUIMaxRangeVisualId.assign(other.mUIMaxRangeVisualId, 0U, ~0U);
}

/** Copy-assigns one already-constructed `UnitWeaponInfo` over another. */
UnitWeaponInfo& UnitWeaponInfo::operator=(
  const UnitWeaponInfo& other
)
{
  // Aliasing is absorbed by the fastvector copy lane and by fa::string::assign.
  mCat1.mUniverse = other.mCat1.mUniverse;
  mCat1.mBits.mFirstWordIndex = other.mCat1.mBits.mFirstWordIndex;
  {
    mCat1.mBits.mWords = other.mCat1.mBits.mWords;
  }

  mCat2.mUniverse = other.mCat2.mUniverse;
  mCat2.mBits.mFirstWordIndex = other.mCat2.mBits.mFirstWordIndex;
  {
    mCat2.mBits.mWords = other.mCat2.mBits.mWords;
  }

  mLayer = other.mLayer;
  mMinRadius = other.mMinRadius;
  mMaxRadius = other.mMaxRadius;
  mEffectiveRadius = other.mEffectiveRadius;

  mUIMinRangeVisualId.assign(other.mUIMinRangeVisualId, 0U, ~0U);
  mUIMaxRangeVisualId.assign(other.mUIMaxRangeVisualId, 0U, ~0U);

  return *this;
}

/**
 * Loads category masks, layer/radius lanes, and both UI range visual-id
 * strings from one archive payload.
 */
void UnitWeaponInfo::MemberDeserialize(
  scfa::ReadArchive* const archive
)
{
  if (!archive) {
    return;
  }

  const scfa::RRef ownerRef{};
  archive->Read(scfa::RTypeOf<EntityCategorySet>(), &mCat1, ownerRef);
  archive->Read(scfa::RTypeOf<EntityCategorySet>(), &mCat2, ownerRef);
  archive->Read(scfa::RTypeOf<ELayer>(), &mLayer, ownerRef);
  archive->ReadFloat(&mMinRadius);
  archive->ReadFloat(&mMaxRadius);
  archive->ReadFloat(&mEffectiveRadius);
  archive->ReadString(&mUIMinRangeVisualId);
  archive->ReadString(&mUIMaxRangeVisualId);
}

/**
 * Stores category masks, layer/radius lanes, and both UI range visual-id
 * strings into one archive payload.
 */
void UnitWeaponInfo::MemberSerialize(
  scfa::WriteArchive* const archive
) const
{
  if (!archive) {
    return;
  }

  const scfa::RRef ownerRef{};
  archive->Write(scfa::RTypeOf<EntityCategorySet>(), &mCat1, ownerRef);
  archive->Write(scfa::RTypeOf<EntityCategorySet>(), &mCat2, ownerRef);
  archive->Write(scfa::RTypeOf<ELayer>(), &mLayer, ownerRef);
  archive->WriteFloat(mMinRadius);
  archive->WriteFloat(mMaxRadius);
  archive->WriteFloat(mEffectiveRadius);
  archive->WriteString(const_cast<fa::string*>(&mUIMinRangeVisualId));
  archive->WriteString(const_cast<fa::string*>(&mUIMaxRangeVisualId));
}

SSTIUnitVariableData& Unit::VarDat() noexcept
{
  return mUnitVarDat;
}

SSTIUnitVariableData const& Unit::VarDat() const noexcept
{
  return mUnitVarDat;
}

/**
 * Returns cached reflection descriptor for `Unit`.
 */
scfa::RType* Unit::StaticGetClass()
{
  return scfa::RTypeOf<Unit>();
}

/**
 * Returns cached reflection descriptor for `Unit`.
 */
scfa::RType* Unit::GetClass() const
{
  return StaticGetClass();
}

/**
 * Packs `{this, GetClass()}` as a reflection reference handle.
 */
scfa::RRef Unit::GetDerivedObjectRef()
{
  return scfa::MakeSelfRef(this);
}
namespace moho
{
  bool sim_DeferBlipUnlinks = true;

  bool sim_ParallelBlipFlush = true;

  int sim_DeferBlipUnlinksTicks = 4;

  TConVar<bool> gTConVar_sim_DeferBlipUnlinks(
    "sim_DeferBlipUnlinks",
    "Take dropped blips-in-range lists off their weak chains in bulk every few ticks (same results, less work).",
    &sim_DeferBlipUnlinks
  );

  TConVar<bool> gTConVar_sim_ParallelBlipFlush(
    "sim_ParallelBlipFlush",
    "Run sim_DeferBlipUnlinks' bulk unlink on sim workers, one weak chain per job (same chains; needs sim_Workers > "
    "0).",
    &sim_ParallelBlipFlush
  );

  TConVar<int> gTConVar_sim_DeferBlipUnlinksTicks(
    "sim_DeferBlipUnlinksTicks",
    "Ticks between the bulk unlinks of sim_DeferBlipUnlinks (at least 1).",
    &sim_DeferBlipUnlinksTicks
  );
} // namespace moho

namespace
{
  using BlipList = scfa::core::FastVectorN<moho::WeakPtr<moho::Entity>, 20>;

  /**
   * Added in our engine implementation (`sim_DeferBlipUnlinks`): the replaced (or, as a unit dies,
   * dropped) heap blocks of `Unit::mBlipsInRange`.
   *
   * Every refresh drops the old list, and dropping a weak pointer walks its owner's chain from the
   * head to find it. Every other unit in range linked onto that chain since, ahead of it, so each
   * drop walks nearly the whole chain - in a large fight, most of `UpdateBlipsInRange`.
   *
   * Instead the old heap block is kept, its nodes still on their chains, and every
   * `sim_DeferBlipUnlinksTicks` ticks (or once enough are waiting) every chain they are on is walked
   * once and they are all spliced out. Splicing never reorders the nodes that stay, and a new node
   * always goes in at the head, so each chain holds exactly the live nodes, in exactly the order,
   * the immediate drops leave. Until then the waiting nodes are referenced by nothing: an owner that
   * dies meanwhile blanks them with the rest of its chain, and the walk skips them. Sim thread only,
   * like all chain work.
   */
  class DeferredBlipUnlinks
  {
  public:
    /// Takes over `list`'s heap block, if it has one; the list is left empty either way.
    void Adopt(
      BlipList& list,
      const std::uint32_t tick
    )
    {
      const std::uint32_t interval = static_cast<std::uint32_t>(std::max(moho::sim_DeferBlipUnlinksTicks, 1));
      if (tick - mTick >= interval) {
        Flush();
        mTick = tick;
      }
      Park(list);
    }

    /// `Adopt` without the flush check, for a dying unit's list.
    void Park(
      BlipList& list
    )
    {
      const BlipList::ReleasedBlock released = list.ReleaseHeapStorage();
      if (released.begin == nullptr) {
        list.ResetStorageToInline();
        return;
      }
      mBlocks.push_back(released);
      mNodeCount += static_cast<std::size_t>(released.end - released.begin);
      if (mNodeCount >= kFlushNodeCount) {
        Flush();
      }
    }

    /// Splices every waiting node out of its chain and frees the blocks.
    void Flush()
    {
      if (mBlocks.empty()) {
        return;
      }

      mChains.clear();
      for (const BlipList::ReleasedBlock& block : mBlocks) {
        for (const moho::WeakPtr<moho::Entity>* node = block.begin; node != block.end; ++node) {
          if (node->ownerLinkSlot != nullptr) {
            mChains.push_back(node->ownerLinkSlot);
          }
        }
      }
      std::sort(mChains.begin(), mChains.end());
      std::sort(mBlocks.begin(), mBlocks.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.begin < rhs.begin;
      });

      const auto isWaiting = [this](const moho::WeakPtrNode* const node) {
        const auto after =
          std::upper_bound(mBlocks.begin(), mBlocks.end(), node, [](const auto* const value, const auto& block) {
          return value < block.begin;
        });
        return after != mBlocks.begin() && node < std::prev(after)->end;
      };
      mChainRuns.clear();
      for (auto first = mChains.begin(); first != mChains.end();) {
        const auto last = std::upper_bound(first, mChains.end(), *first);
        mChainRuns.push_back(ChainRun{*first, static_cast<std::size_t>(last - first)});
        first = last;
      }

      // Added in our engine implementation (sim_ParallelBlipFlush): every chain is independent -
      // its head lives in its owner and each parked node is on exactly one chain - so the walks
      // can run on the sim workers; each chain ends the same whichever thread walks it.
      constexpr std::size_t kMinParallelChains = 64u;
      constexpr std::size_t kChainGrain = 16u;
      if (
        moho::sim_ParallelBlipFlush && mChainRuns.size() >= kMinParallelChains && !moho::IsSimWorkerThread() &&
        moho::CSimWorkerPool::ParallelEnabled()
      ) {
        moho::CSimWorkerPool::Get().ParallelFor(
          mChainRuns.size(), kChainGrain, [this, &isWaiting](const std::size_t begin, const std::size_t end) {
          for (std::size_t index = begin; index < end; ++index) {
            moho::WeakPtr<moho::Entity>::SpliceOutOfChain(mChainRuns[index].head, mChainRuns[index].count, isWaiting);
          }
        }
        );
      } else {
        for (const ChainRun& run : mChainRuns) {
          moho::WeakPtr<moho::Entity>::SpliceOutOfChain(run.head, run.count, isWaiting);
        }
      }

      for (const BlipList::ReleasedBlock& block : mBlocks) {
        BlipList::FreeReleasedBlock(block);
      }
      mBlocks.clear();
      mNodeCount = 0;
    }

  private:
    static constexpr std::size_t kFlushNodeCount = 1u << 20;

    struct ChainRun
    {
      moho::WeakObject* head;
      std::size_t count;
    };

    std::vector<BlipList::ReleasedBlock> mBlocks;
    std::vector<moho::WeakObject*> mChains;
    std::vector<ChainRun> mChainRuns;
    std::size_t mNodeCount = 0;
    std::uint32_t mTick = 0;
  };

  [[nodiscard]] DeferredBlipUnlinks& BlipListUnlinks()
  {
    static DeferredBlipUnlinks unlinks;
    return unlinks;
  }
  template <class T>
  void DeleteAndNull(
    T*& object
  ) noexcept
  {
    T* const oldObject = object;
    object = nullptr;
    delete oldObject;
  }

  void DestroyUnitEconomyRequest(
    CEconRequest*& request
  ) noexcept
  {
    CEconRequest* const oldRequest = request;
    request = nullptr;
    if (oldRequest == nullptr) {
      return;
    }

    oldRequest->mNode.ListUnlink();
    delete oldRequest;
  }

  void DestroyUnitExtraStorage(
    CEconStorage*& storage
  ) noexcept
  {
    CEconStorage* const oldStorage = storage;
    storage = nullptr;
    delete oldStorage;
  }

  void DestroyUnitEconomyEvents(
    Unit& unit
  ) noexcept
  {
    while (!unit.mEconomyEventListHead.empty()) {
      delete unit.mEconomyEventListHead.front();
    }
  }

  void ClearUnitWeakReferences(
    Unit& unit
  ) noexcept
  {
    unit.CreatorRef.UnlinkFromOwnerChain();
    unit.TransportedByRef.UnlinkFromOwnerChain();
    unit.AssignedTransportRef.UnlinkFromOwnerChain();
    unit.FocusEntityRef.UnlinkFromOwnerChain();
    unit.TargetBlipEntityRef.UnlinkFromOwnerChain();
    unit.GuardedUnitRef.UnlinkFromOwnerChain();
    unit.mInfoCache.mFormationLeadRef.UnlinkFromOwnerChain();

    // Changed in our engine implementation (sim_DeferBlipUnlinks): a heap-held list joins
    // the deferred bulk unlink instead of walking each blip's chain now; see
    // `DeferredBlipUnlinks`.
    if (sim_DeferBlipUnlinks && !unit.mBlipsInRange.UsesInlineStorage()) {
      BlipListUnlinks().Park(unit.mBlipsInRange);
      return;
    }

    for (WeakPtr<Entity>& blip : unit.mBlipsInRange) {
      blip.UnlinkFromOwnerChain();
    }
    unit.mBlipsInRange.ResetStorageToInline();
  }

  void ClearGuardedByOwners(
    Unit& unit
  )
  {
    std::vector<Unit*> guardedByUnits;
    if (!unit.GuardedByList.Empty()) {
      guardedByUnits.reserve(unit.GuardedByList.Size());

      for (Entity* const entry : unit.GuardedByList.mVec) {
        Unit* const guardedByUnit = static_cast<Unit*>(entry);
        if (guardedByUnit != nullptr) {
          guardedByUnits.push_back(guardedByUnit);
        }
      }
    }

    for (Unit* const guardedByUnit : guardedByUnits) {
      guardedByUnit->SetGuardedUnit(nullptr);
    }

    unit.GuardedByList.mVec.ResetStorageToInline();
    unit.GuardedByList.ListUnlinkSelf();
    unit.SetGuardedUnit(nullptr);
  }
