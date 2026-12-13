// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "platform/FieldOrder.h"
#include <cstddef>
#include <cstdint>

#include <memory>
#include "legacy/containers/Vector.h"
#include "moho/render/camera/VTransform.h"

namespace gpg
{
  class RType;
}

namespace moho
{
  class CAniDefaultSkel;
  struct SScmFile;

  struct SAniSkelBoneNameIndex
  {
    const char* mBoneName;   // +0x00
    std::int32_t mBoneIndex; // +0x04
  };

  SCFA_LAYOUT_ASSERT(
    offsetof(SAniSkelBoneNameIndex, mBoneName) == 0x00,
    "SAniSkelBoneNameIndex::mBoneName offset must be 0x00"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(SAniSkelBoneNameIndex, mBoneIndex) == 0x04,
    "SAniSkelBoneNameIndex::mBoneIndex offset must be 0x04"
  );
  SCFA_LAYOUT_ASSERT(sizeof(SAniSkelBoneNameIndex) == 0x08, "SAniSkelBoneNameIndex size must be 0x08");

  struct SAniSkelBone
  {
    const char* mBoneName;         // +0x00
    std::int32_t mParentBoneIndex; // +0x04
    // +0x08: the bone's rest transform in parent space. CAnimationManipulator::
    // MoveManipulator (0x0063FDD0) inverts the VTransform at +0x08 (0x0063EE30 returns
    // &skel->mBones[idx], the caller passes +8 to VTransform::Inverse), and
    // CAniDefaultSkel seeds +0x08 with 1.0f = the identity quaternion's scalar lane.
    // Layout is orient_ (w,x,y,z) at +0x08 and pos_ at +0x18, exactly the SCM bone
    // record's rotation lanes (+0x4C..+0x58) followed by its position lanes
    // (+0x40..+0x48), which CAniSkel's loader copies verbatim.
    VTransform mLocalTransform; // +0x08
    VTransform mBoneTransform;  // +0x24
    float mBoundsMinX;          // +0x40
    float mBoundsMinY;          // +0x44
    float mBoundsMinZ;          // +0x48
    float mBoundsMaxX;          // +0x4C
    float mBoundsMaxY;          // +0x50
    float mBoundsMaxZ;          // +0x54
  };

  SCFA_LAYOUT_ASSERT(offsetof(SAniSkelBone, mBoneName) == 0x00, "SAniSkelBone::mBoneName offset must be 0x00");
  SCFA_LAYOUT_ASSERT(
    offsetof(SAniSkelBone, mParentBoneIndex) == 0x04,
    "SAniSkelBone::mParentBoneIndex offset must be 0x04"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(SAniSkelBone, mLocalTransform) == 0x08,
    "SAniSkelBone::mLocalTransform offset must be 0x08"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(SAniSkelBone, mBoneTransform) == 0x24,
    "SAniSkelBone::mBoneTransform offset must be 0x24"
  );
  SCFA_LAYOUT_ASSERT(offsetof(SAniSkelBone, mBoundsMinX) == 0x40, "SAniSkelBone::mBoundsMinX offset must be 0x40");
  SCFA_LAYOUT_ASSERT(offsetof(SAniSkelBone, mBoundsMinY) == 0x44, "SAniSkelBone::mBoundsMinY offset must be 0x44");
  SCFA_LAYOUT_ASSERT(offsetof(SAniSkelBone, mBoundsMinZ) == 0x48, "SAniSkelBone::mBoundsMinZ offset must be 0x48");
  SCFA_LAYOUT_ASSERT(offsetof(SAniSkelBone, mBoundsMaxX) == 0x4C, "SAniSkelBone::mBoundsMaxX offset must be 0x4C");
  SCFA_LAYOUT_ASSERT(offsetof(SAniSkelBone, mBoundsMaxY) == 0x50, "SAniSkelBone::mBoundsMaxY offset must be 0x50");
  SCFA_LAYOUT_ASSERT(offsetof(SAniSkelBone, mBoundsMaxZ) == 0x54, "SAniSkelBone::mBoundsMaxZ offset must be 0x54");
  SCFA_LAYOUT_ASSERT(sizeof(SAniSkelBone) == 0x58, "SAniSkelBone size must be 0x58");

  class CAniSkel
  {
  public:
    static gpg::RType* sType;

    /**
     * Address: 0x0054A0A0 (FUN_0054A0A0,
     * ??0CAniSkel@Moho@@QAE@ABV?$shared_ptr@$$CBUSScmFile@Moho@@@boost@@@Z)
     * Mangled: ??0CAniSkel@Moho@@QAE@ABV?$shared_ptr@$$CBUSScmFile@Moho@@@boost@@@Z
     *
     * IDA signature:
     * Moho::CAniSkel *__userpurge CAniSkel(Moho::CAniSkel *this, boost::shared_ptr<const SScmFile> *file);
     *
     * What it does:
     * Parses the SScmFile skeleton chunk: fills the bone vector and the
     * bone-name to index table, converts each on-disk 3x4 bone matrix to a
     * quaternion transform, sorts the name table (strcmp, index tie-break),
     * and rebuilds per-bone bounds.
     */
    explicit CAniSkel(const std::shared_ptr<const SScmFile>& file);

    /**
     * Engine addition (`RScmResource::DropGeometry`): the same file's start in another buffer. The
     * bone names point into it. Nothing recomputes the bone bounds afterwards.
     */
    void RebindFile(const std::shared_ptr<const SScmFile>& file);

    /**
     * Address: 0x0054A370 (FUN_0054A370, scalar deleting destructor thunk)
     * Mangled: ??_GCAniSkel@Moho@@UAEPAXI@Z
     *
     * What it does:
     * Tears down bone containers/shared state and optionally deletes `this`.
     */
    virtual ~CAniSkel();

    /**
     * Address: 0x00549E20 (FUN_00549E20)
     *
     * unsigned int
     *
     * IDA signature:
     * int __userpurge FUN_00549e20@<eax>(int this@<esi>, uint index@<edi>);
     *
     * What it does:
     * Returns a bone pointer for a valid index, otherwise null.
     */
    [[nodiscard]] const SAniSkelBone* GetBone(std::uint32_t boneIndex) const;

    /**
     * Address: 0x0054A7B0 (FUN_0054A7B0)
     *
     * char const *
     *
     * IDA signature:
     * int __thiscall FUN_0054a7b0(void *this, byte *name);
     *
     * What it does:
     * Binary-searches the sorted bone-name table and returns index or `-1`.
     */
    [[nodiscard]] std::int32_t FindBoneIndex(const char* boneName) const;

    /**
     * Address: 0x0054AC90 (FUN_0054AC90)
     *
     * What it does:
     * Returns a shared pointer to process-global default skeleton storage.
     */
    [[nodiscard]] static std::shared_ptr<const CAniSkel> GetDefaultSkeleton();

    /**
     * Address: 0x0054A540 (FUN_0054A540)
     * Mangled: ?UpdateBoneBounds@CAniSkel@Moho@@AAEXXZ
     *
     * What it does:
     * Rebuilds per-bone min/max bounds from SCM sample mapping data.
     */
    void UpdateBoneBounds();

    /**
     * Address: 0x0054A840 (FUN_0054A840)
     *
     * IDA signature:
     * int* __userpurge sub_54A840@<eax>(
     *   CAniSkel* skeleton@<ebx>, fa::vector<int>* outIndices, int parentBoneIndex);
     *
     * What it does:
     * Collects the indices of every bone whose parent is `parentBoneIndex`.
     * The skeleton stores only the upward link (`SAniSkelBone::mParentBoneIndex`),
     * so the children are found by scanning the whole bone array
     * (0x0054A853: stride 88 = `sizeof(SAniSkelBone)`, comparing +0x04).
     */
    void CollectChildBoneIndices(std::int32_t parentBoneIndex, fa::vector<std::int32_t>& outIndices) const;

#if SCFA_ARCH_64BIT
    /// Engine addition (sim_PoseDeltaRest): fills `mSubtreeMasks` from the bones' parent indices. Both constructors
    /// call it after the bones are set.
    void BuildSubtreeMasks();

    /// Engine addition (sim_PoseDeltaRest): per bone, the bits of the bone itself and of every bone below it. Empty
    /// when the skeleton has more than 64 bones or a bone whose parent does not come before it, because a pose then
    /// takes the binary's whole-pose steps.
    fa::vector<std::uint64_t> mSubtreeMasks;

    /// Engine addition (sim_AnimRestCache): per bone, `mLocalTransform.Inverse()`, made with the subtree masks. The
    /// rest transforms never change after the bones are set, so each entry is the value the update would compute.
    fa::vector<VTransform> mRestInverses;

    /// Engine addition (sim_AnimRestCache): bone `boneIndex`'s rest inverse, or null when out of range.
    [[nodiscard]] const VTransform* RestInverse(
      const std::uint32_t boneIndex
    ) const noexcept
    {
      return boneIndex < mRestInverses.size() ? &mRestInverses[boneIndex] : nullptr;
    }
#endif

  public:
    SCFA_PACKED_PLACE(fa::vector<SAniSkelBone> mBones);                    // +0x0C
    SCFA_PACKED_PLACE(fa::vector<SAniSkelBoneNameIndex> mBoneNameToIndex); // +0x1C
    std::shared_ptr<const SScmFile> mFile;              // +0x04
    SCFA_RETAIL_PLACE(fa::vector<SAniSkelBone> mBones); // +0x0C
    SCFA_RETAIL_PLACE(fa::vector<SAniSkelBoneNameIndex> mBoneNameToIndex); // +0x1C

  protected:
    CAniSkel() = default;
  };

  SCFA_LAYOUT_ASSERT(offsetof(CAniSkel, mFile) == 0x04, "CAniSkel::mFile offset must be 0x04");
  SCFA_LAYOUT_ASSERT(offsetof(CAniSkel, mBones) == 0x0C, "CAniSkel::mBones offset must be 0x0C");
  SCFA_LAYOUT_ASSERT(offsetof(CAniSkel, mBoneNameToIndex) == 0x1C, "CAniSkel::mBoneNameToIndex offset must be 0x1C");
  SCFA_LAYOUT_ASSERT(sizeof(CAniSkel) == 0x2C, "CAniSkel size must be 0x2C");
} // namespace moho
