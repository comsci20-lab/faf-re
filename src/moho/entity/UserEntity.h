// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>
#include <cstdint>

#include <memory>
#include "legacy/containers/String.h"
#include "moho/audio/CSndParams.h"
#include "moho/containers/TDatList.h"
#include "moho/entity/SSTIEntityVariableData.h"
#include "moho/mesh/Mesh.h"
#include "moho/misc/WeakObject.h"
#include "moho/render/camera/VTransform.h"
#include "moho/misc/WeakObject.h"
#include "moho/vision/VisionDB.h"
#include "Wm3Box3.h"

namespace moho
{
  class CWldSession;
  class UserUnit;
  class UserCommandQueue;
  class CAniPose;
  class MeshInstance;
  class CD3DBatchTexture;
  class UserArmy;
  class CSndParams;
  struct REntityBlueprint;

  /**
   * Not in the binary (the game never sets it): the map editor's "Game units" off. While set, a unit's mesh stays
   * hidden whatever its visibility mode. Drawing only: nothing the sim reads.
   */
  extern bool ed_HideUserUnits;

  class UserEntity : public WeakObject
  {
  public:
    // Weak references use the WeakObject base at +0x08, the entity's only one,
    // so `WeakPtr<UserEntity>` needs no `WeakBase`. The canonical inline
    // attachment vector supplies the original eight-byte alignment, leaving
    // +0x04 as vfptr padding rather than a second weak-reference head.

    /**
     * Address: 0x008B85E0 (FUN_008B85E0, ??0UserEntity@Moho@@QAE@AAVCWldSession@1@ABUSCreateEntityParams@1@@Z)
     *
     * What it does:
     * Initializes runtime links/state, copies create params, seeds variable data,
     * derives owner army/category mask from entity id, then registers in session spatial DB.
     */
    UserEntity(CWldSession& session, const SCreateEntityParams& createParams);

    /**
     * Address: 0x008B87A0 (FUN_008B87A0, ??1UserEntity@Moho@@UAE@XZ)
     *
     * What it does:
     * Tears down mesh/pose/runtime links and detaches this user-entity from
     * spatial/auxiliary runtime systems.
     */
    virtual ~UserEntity();

    /**
     * Address: 0x008B8CD0 (FUN_008B8CD0, ?Tick@UserEntity@Moho@@UAEXVCSeqNo@2@@Z)
     *
     * What it does:
     * Base user-entity tick hook; default implementation is a no-op.
     */
    virtual void Tick(std::int32_t seqNo);

    /**
     * Address: 0x008B84D0 (FUN_008B84D0, ?IsUserUnit@UserEntity@Moho@@UBEPBVUserUnit@2@XZ)
     *
     * What it does:
     * Returns typed const unit view when this entity is a user-unit.
     */
    [[nodiscard]] virtual const UserUnit* IsUserUnit() const;

    /**
     * Address: 0x008B84C0 (FUN_008B84C0, ?IsUserUnit@UserEntity@Moho@@UAEPAVUserUnit@2@XZ)
     *
     * What it does:
     * Returns typed mutable unit view when this entity is a user-unit.
     */
    [[nodiscard]] virtual UserUnit* IsUserUnit();

    /**
     * Address: 0x008B84E0 (FUN_008B84E0, ?GetUniformScale@UserEntity@Moho@@UBEMXZ)
     *
     * What it does:
     * Returns model uniform-scale multiplier.
     */
    [[nodiscard]] virtual float GetUniformScale() const;

    /**
     * Address: 0x008B8510 (FUN_008B8510, ?GetCommandQueue@UserEntity@Moho@@UBEPBVUserCommandQueue@2@XZ)
     *
     * What it does:
     * Returns read-only command queue for this entity.
     */
    [[nodiscard]] virtual const UserCommandQueue* GetCommandQueue() const;

    /**
     * Address: 0x008B84F0 (FUN_008B84F0, ?GetCommandQueue@UserEntity@Moho@@UAEPAVUserCommandQueue@2@XZ)
     *
     * What it does:
     * Returns mutable command queue for this entity.
     */
    [[nodiscard]] virtual UserCommandQueue* GetCommandQueue();

    /**
     * Address: 0x008B8520 (FUN_008B8520, ?GetFactoryCommandQueue@UserEntity@Moho@@UBEPBVUserCommandQueue@2@XZ)
     *
     * What it does:
     * Returns read-only factory command queue for this entity.
     */
    [[nodiscard]] virtual const UserCommandQueue* GetFactoryCommandQueue() const;

    /**
     * Address: 0x008B8500 (FUN_008B8500, ?GetFactoryCommandQueue@UserEntity@Moho@@UAEPAVUserCommandQueue@2@XZ)
     *
     * What it does:
     * Returns mutable factory command queue for this entity.
     */
    [[nodiscard]] virtual UserCommandQueue* GetFactoryCommandQueue();

    /**
     * Address: 0x008B8EB0 (FUN_008B8EB0, ?UpdateEntityData@UserEntity@Moho@@UAEXABUSSTIEntityVariableData@2@@Z)
     *
     * What it does:
     * Applies replicated variable snapshot data to the user-entity.
     */
    virtual void UpdateEntityData(const SSTIEntityVariableData& variableData);
#if SCFA_ARCH_64BIT
    /// sim_SyncEntityDelta: the whole record this short one stands for (the copy with `payload` over it), applied.
    void UpdateEntityHotData(const SSTIEntityHotData& payload);
#endif

    /**
     * Engine addition, not recovered from the binary: `UpdateEntityData` in three steps, so the
     * sync apply (`wld_ParallelSync`) can run the middle one on user workers. `UpdateEntityData`
     * is exactly Begin, Apply, Finish in that order.
     * - Begin works out what changed and does the steps that must precede the assignment: the
     *   focus-army damage notification (UI Lua) and the session's recon-visibility set.
     * - Apply assigns the snapshot and updates the mesh instance; for an update that
     *   `EntityDataUpdateIsLocal` accepts it writes only this entity and its mesh instance.
     * - Finish republishes the spatial bounds and updates visibility and the vision handle.
     */
    struct SEntityDataUpdate
    {
      bool mRequiresMeshRebuild = false;
      bool mScaleChanged = false;
      bool mStanceOrSpatialUpdateNeeded = false;
      bool mMeshBoundsDirty = false;
    };

    [[nodiscard]] SEntityDataUpdate BeginEntityDataUpdate(const SSTIEntityVariableData& variableData);
    void ApplyEntityDataUpdate(const SSTIEntityVariableData& variableData, SEntityDataUpdate& update);
    void FinishEntityDataUpdate(const SSTIEntityVariableData& variableData, const SEntityDataUpdate& update);
    /// Works out, after Apply, the mesh bounds Finish reads (`wld_ParallelSyncPrep`); writes only the mesh instance.
    void PrepareEntityDataFinish(const SEntityDataUpdate& update) const;

    /**
     * Engine addition: true when Begin and Apply for this snapshot touch nothing outside this
     * entity, its mesh instance and its own pose handles: no mesh rebuild, no change of
     * recon-visibility mode, sound handle or underlay texture, and no focus-army damage
     * notification.
     */
    [[nodiscard]] bool EntityDataUpdateIsLocal(const SSTIEntityVariableData& variableData) const;

    /// Engine addition (wld_SyncPrefetch): asks for the cache lines the sync apply's main-thread loops read first.
    void PrefetchSync() const noexcept
    {
      __builtin_prefetch(this, 0, 1);
      __builtin_prefetch(&mVariableData.mHealth, 0, 1);
      __builtin_prefetch(&mArmy, 0, 1);
    }

    /// Engine addition: true when Begin would run the focus-army damage notification (UI Lua).
    [[nodiscard]] bool EntityDataUpdateRunsLua(const SSTIEntityVariableData& variableData) const;

    /**
     * Address: 0x008B9580 (FUN_008B9580, ?UpdateVisibility@UserEntity@Moho@@UAEXXZ)
     *
     * What it does:
     * Updates render visibility state against active intel/view rules.
     */
    virtual void UpdateVisibility();

    /**
     * Address: 0x008B9670 (FUN_008B9670, ?OrphanUpdate@UserEntity@Moho@@QAEXXZ)
     *
     * What it does:
     * Destroys this orphan entity when the focus-army lane is invalid/missing,
     * when the entity is on underwater-only layers, or when focus army vision
     * can currently see its world position.
     */
    void OrphanUpdate();

    /**
     * Address: 0x008B8530 (FUN_008B8530, ?RequiresUIRefresh@UserEntity@Moho@@UBE_NXZ)
     *
     * What it does:
     * Returns whether UI refresh is requested by replicated state.
     */
    [[nodiscard]] virtual bool RequiresUIRefresh() const;

    /**
     * Address: 0x008B8540 (FUN_008B8540, ?IsSelectable@UserEntity@Moho@@UBE_NXZ)
     *
     * What it does:
     * Returns whether this entity belongs to the SELECTABLE category.
     */
    [[nodiscard]] virtual bool IsSelectable() const;

    /**
     * Address: 0x008B85C0 (FUN_008B85C0, ?IsBeingBuilt@UserEntity@Moho@@UBE_NXZ)
     *
     * What it does:
     * Returns replicated "being built" state.
     */
    [[nodiscard]] virtual bool IsBeingBuilt() const;

    /**
     * Address: 0x008B85D0 (FUN_008B85D0, ?NotifyFocusArmyUnitDamaged@UserEntity@Moho@@UAEXXZ)
     *
     * What it does:
     * Hook fired when focused army unit damage is detected.
     */
    virtual void NotifyFocusArmyUnitDamaged();

    /**
     * Address: 0x008B88D0 (FUN_008B88D0, ?CreateMeshInstance@UserEntity@Moho@@MAEX_N@Z)
     *
     * What it does:
     * Creates/initializes render mesh instance and animation pose chain.
     */
    virtual void CreateMeshInstance(bool forUnitPose);

    /**
     * Address: 0x008B8B10 (FUN_008B8B10, ?DestroyMeshInstance@UserEntity@Moho@@MAEXXZ)
     *
     * What it does:
     * Releases mesh instance and animation pose resources.
     */
    virtual void DestroyMeshInstance();

    /**
     * After a mesh rebuild, carries the old mesh's pose into the new mesh's pose when both use one skeleton
     * (the two pose copies at 0x008B9180 and 0x008B9200 in UpdateEntityData). Returns whether the skeletons
     * matched.
     */
    [[nodiscard]] static bool
    RestorePoseAfterMeshRebuild(const std::shared_ptr<CAniPose>& destination, const std::shared_ptr<CAniPose>& source);

    /**
     * Address: 0x008B8BB0 (FUN_008B8BB0, ?GetMeshInstance@UserEntity@Moho@@QBEPAVMeshInstance@2@XZ)
     *
     * What it does:
     * Returns the current mesh-instance pointer lane.
     */
    [[nodiscard]] MeshInstance* GetMeshInstance() const;

    /**
     * Address: 0x007FD3F0 (FUN_007FD3F0, Moho::UserEntity::GetSelectionBracketTexture)
     *
     * What it does:
     * Selects UI selection-bracket texture lane from alliance relation and unit
     * intel-state flags.
     */
    [[nodiscard]] std::shared_ptr<CD3DBatchTexture> GetSelectionBracketTexture(const UserArmy* viewingArmy) const;

    /**
     * Address: 0x008B97C0 (FUN_008B97C0,
     * ?IsInCategory@UserEntity@Moho@@QBE_NABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z)
     *
     * What it does:
     * Resolves category bitset and tests membership for this entity category id.
     */
    [[nodiscard]] bool IsInCategory(const fa::string& category) const;

    /**
     * Address: 0x008B8CF0 (FUN_008B8CF0, ?GetInterpolatedTransform@UserEntity@Moho@@QBE?AVVTransform@2@M@Z)
     *
     * What it does:
     * Updates cached interpolated transform for `interpolationAlpha` and
     * returns the cached transform by value.
     */
    [[nodiscard]] VTransform GetInterpolatedTransform(float interpolationAlpha) const;

    /**
     * Address: 0x007EC2F0 (FUN_007EC2F0, ?GetInterpolatedPosition@UserEntity@Moho@@QBE?AV?$Vector3@M@Wm3@@M@Z)
     *
     * What it does:
     * Returns interpolated world-position lanes extracted from
     * `GetInterpolatedTransform(interpolationAlpha)`.
     */
    [[nodiscard]] Wm3::Vec3f GetInterpolatedPosition(float interpolationAlpha) const;

    /**
     * Address: 0x008B8BC0 (FUN_008B8BC0, ?SetPose@UserEntity@Moho@@QAEXABV?$shared_ptr@VCAniPose@Moho@@@boost@@@Z)
     *
     * What it does:
     * Applies one shared animation pose to both runtime pose lanes, ensures
     * static-pose mesh stance mode, and refreshes spatial-db bounds.
     */
    void SetPose(const std::shared_ptr<CAniPose>& pose);

    /**
     * Address: 0x00838030 (FUN_00838030, ?GetAttachmentParent@UserEntity@Moho@@QAEPAV12@XZ)
     * Mangled: ?GetAttachmentParent@UserEntity@Moho@@QAEPAV12@XZ
     *
     * What it does:
     * Resolves the current attachment-parent entity id against the owning
     * session entity map and returns the live parent entity when present.
     */
    [[nodiscard]] UserEntity* GetAttachmentParent();

  public:
    CWldSession* mSession; // 0x0C
    /// The entity's registration in the session's mesh spatial database. The
    /// constructor registers it at 0x008B8721 against `CWldSession + 0x50`
    /// (`SpatialDB_MeshInstance::Register`, 0x00501A80) with the category
    /// routing mask, and `~SpatialDB_MeshInstance` (0x00501BC0) unregisters it
    /// as an ordinary member destructor at 0x008B888D.
    SpatialDBEntry<UserEntity> mSpatialDbEntry; // 0x10
    VisionDB::Handle* mVisionHandle;            // 0x18
    std::shared_ptr<CAniPose> mPosePrimary;     // 0x1C
    std::shared_ptr<CAniPose> mPoseSecondary;   // 0x24
    MeshInstance* mMeshInstance;                // 0x2C
    /**
     * The entity's own ambient sound loop, stored inline rather than behind a
     * pointer. `CUserSoundManager::UpdateSoundRequests` takes its address as
     * the `HSndEntityLoop*` argument to `StartEntityLoop`
     * (`lea eax, [esi+30h]` at 0x008ACAD5) and reads `mLoopIndex == -1` at
     * 0x008ACA5B as "this entity's ambient loop is not currently playing".
     *
     * The three lanes were previously modelled as separate fields
     * (`mRuntimeLinkHead` / `mRuntimeSelectionToken` / `mCachedAmbientSound`),
     * which is why the ambient loop had no way to be started: nothing could
     * form the `HSndEntityLoop*` the sound manager needs. They line up exactly:
     * `~UserEntity` drains the handle's weak chain at +0x30, the
     * constructor seeds `mLoopIndex` at +0x34 with -1, and `UpdateEntityData`
     * refreshes `mParams` at +0x38 from the replicated ambient sound.
     */
    HSndEntityLoop mAmbientLoop;           // 0x30
    HSndEntityLoop* mRumbleLoopHandle;     // 0x3C
    std::int32_t mLastFocusDamageGameTick; // 0x40
    SCreateEntityParams mParams;           // 0x44
    SSTIEntityVariableData mVariableData;  // 0x50
    UserArmy* mArmy;                       // 0x120
    VTransform mTransform;                 // 0x124
    float mLastInterpAmt;                  // 0x140
    std::uint8_t mHasInitialUpdate;        // 0x144
    /// Set by `CWldSession::OrphanEntity` (0x008941ED) when the sim is done
    /// with the entity but the client still has it on screen.
    std::uint8_t mMarkedForDeletion; // 0x145
    std::uint8_t pad_0146_0147[0x02]{};
  };

  // Enforced unconditionally: `UserUnit` derives from this class and its own
  // members only land on the binary offsets while the base is exactly 0x148
  // bytes, so a regression here has to fail loudly rather than silently
  // shifting every unit field.
  SCFA_LAYOUT_ASSERT(sizeof(UserEntity) == 0x148, "UserEntity size must be 0x148");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mSession) == 0x0C, "UserEntity::mSession offset must be 0x0C");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, weakLinkHead_) == 0x08, "UserEntity weak base head offset must be 0x08");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mSpatialDbEntry) == 0x10, "UserEntity::mSpatialDbEntry offset must be 0x10");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mVisionHandle) == 0x18, "UserEntity::mVisionHandle offset must be 0x18");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mPosePrimary) == 0x1C, "UserEntity::mPosePrimary offset must be 0x1C");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mPoseSecondary) == 0x24, "UserEntity::mPoseSecondary offset must be 0x24");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mMeshInstance) == 0x2C, "UserEntity::mMeshInstance offset must be 0x2C");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mAmbientLoop) == 0x30, "UserEntity::mAmbientLoop offset must be 0x30");
  SCFA_LAYOUT_ASSERT(
    offsetof(UserEntity, mAmbientLoop) + offsetof(HSndEntityLoop, mLoopIndex) == 0x34,
    "UserEntity::mAmbientLoop.mLoopIndex must land at 0x34"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(UserEntity, mAmbientLoop) + offsetof(HSndEntityLoop, mParams) == 0x38,
    "UserEntity::mAmbientLoop.mParams must land at 0x38"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(UserEntity, mRumbleLoopHandle) == 0x3C,
    "UserEntity::mRumbleLoopHandle offset must be 0x3C"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(UserEntity, mLastFocusDamageGameTick) == 0x40,
    "UserEntity::mLastFocusDamageGameTick offset must be 0x40"
  );
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mParams) == 0x44, "UserEntity::mParams offset must be 0x44");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mVariableData) == 0x50, "UserEntity::mVariableData offset must be 0x50");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mArmy) == 0x120, "UserEntity::mArmy offset must be 0x120");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mTransform) == 0x124, "UserEntity::mTransform offset must be 0x124");
  SCFA_LAYOUT_ASSERT(offsetof(UserEntity, mLastInterpAmt) == 0x140, "UserEntity::mLastInterpAmt offset must be 0x140");
  SCFA_LAYOUT_ASSERT(
    offsetof(UserEntity, mHasInitialUpdate) == 0x144,
    "UserEntity::mHasInitialUpdate offset must be 0x144"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(UserEntity, mMarkedForDeletion) == 0x145,
    "UserEntity::mMarkedForDeletion offset must be 0x145"
  );
} // namespace moho
