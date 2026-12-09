// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "platform/FieldOrder.h"
#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "moho/containers/TDatList.h"
#include "Wm3Vector3.h"

namespace gpg
{
  class ReadArchive;
  class RType;
  class WriteArchive;
} // namespace gpg

namespace moho
{
  class CDecalHandle;

  using CDecalHandleListNode = TDatListItem<CDecalHandle, void>;
  using CDecalHandleList = TDatList<CDecalHandle, void>;
  /// Engine addition (sim_DecalSettledSkip, 64-bit): the decals `CDecalBuffer::CleanupTick` still visits, in the
  /// order of the handle list.
  struct SDecalActiveListTag;
  using CDecalActiveNode = TDatListItem<CDecalHandle, SDecalActiveListTag>;
  using CDecalActiveList = TDatList<CDecalHandle, SDecalActiveListTag>;

  struct SDecalInfo
  {
    static gpg::RType* sType;

    /**
     * Address: 0x00778B60 (FUN_00778B60, SDecalInfo::SDecalInfo)
     *
     * What it does:
     * Initializes one default decal payload with empty textures/type and
     * default fidelity.
     */
    SDecalInfo();

    /**
     * Address: 0x0066D210 (FUN_0066D210, Moho::SDecalInfo::SDecalInfo)
     *
     * What it does:
     * Copies position/size/rotation + texture/type strings and seeds runtime
     * decal metadata fields.
     */
    SDecalInfo(
      const Wm3::Vec3f& size,
      const Wm3::Vec3f& position,
      const Wm3::Vec3f& rotation,
      const fa::string& textureNamePrimary,
      const fa::string& textureNameSecondary,
      bool isSplat,
      float lodParam,
      std::uint32_t startTick,
      const fa::string& typeName,
      std::uint32_t armyIndex,
      std::uint32_t fidelity
    );

    /**
     * Address: 0x00742360 (FUN_00742360, Moho::SDecalInfo::~SDecalInfo)
     *
     * What it does:
     * Destroys one decal-info payload. Compiler-synthesized body destroys
     * trailing string `mType` (deallocating when capacity exceeds the SSO
     * limit of 0x10), then runs the eh-vector destructor lane over the
     * two texture-name strings (count=2, stride=sizeof(fa::string))
     * to tear down `mTexName2` and `mTexName1` in reverse declaration
     * order. Aligned `Wm3::Vec3f` lanes are trivial and need no teardown.
     */
    ~SDecalInfo();

    /**
     * Address: 0x0077D470 (FUN_0077D470, Moho::SDecalInfo::MemberDeserialize)
     *
     * What it does:
     * Loads decal position/size/rotation vectors plus texture/type lanes and
     * runtime metadata fields from archive payload.
     */
    void MemberDeserialize(gpg::ReadArchive* archive);

    /**
     * Address: 0x0077D5A0 (FUN_0077D5A0)
     *
     * What it does:
     * Saves decal position/size/rotation vectors, texture/type lanes, and
     * runtime metadata fields to archive payload.
     */
    void MemberSerialize(gpg::WriteArchive* archive) const;

    SCFA_PACKED_PLACE(Wm3::Vec3f mPos);         // +0x00
    SCFA_PACKED_PLACE(Wm3::Vec3f mSize);        // +0x0C
    SCFA_PACKED_PLACE(Wm3::Vec3f mRot);         // +0x18
    SCFA_PACKED_PLACE(std::uint32_t mObj);      // +0x84
    SCFA_PACKED_PLACE(std::uint32_t mArmy);     // +0x88
    SCFA_PACKED_PLACE(std::uint32_t mFidelity); // +0x8C
    SCFA_RETAIL_PLACE(Wm3::Vec3f mPos);         // +0x00
    SCFA_RETAIL_PLACE(Wm3::Vec3f mSize);        // +0x0C
    SCFA_RETAIL_PLACE(Wm3::Vec3f mRot);         // +0x18
    fa::string mTexName1;  // +0x24
    fa::string mTexName2;  // +0x40
    std::uint8_t mIsSplat; // +0x5C
    std::uint8_t mPad5D[0x03];
    float mLODParam;          // +0x60
    std::uint32_t mStartTick; // +0x64
    fa::string mType;         // +0x68
    SCFA_RETAIL_PLACE(std::uint32_t mObj);      // +0x84
    SCFA_RETAIL_PLACE(std::uint32_t mArmy);     // +0x88
    SCFA_RETAIL_PLACE(std::uint32_t mFidelity); // +0x8C
  };

  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mPos) == 0x00, "SDecalInfo::mPos offset must be 0x00");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mSize) == 0x0C, "SDecalInfo::mSize offset must be 0x0C");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mRot) == 0x18, "SDecalInfo::mRot offset must be 0x18");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mTexName1) == 0x24, "SDecalInfo::mTexName1 offset must be 0x24");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mTexName2) == 0x40, "SDecalInfo::mTexName2 offset must be 0x40");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mIsSplat) == 0x5C, "SDecalInfo::mIsSplat offset must be 0x5C");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mLODParam) == 0x60, "SDecalInfo::mLODParam offset must be 0x60");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mStartTick) == 0x64, "SDecalInfo::mStartTick offset must be 0x64");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mType) == 0x68, "SDecalInfo::mType offset must be 0x68");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mObj) == 0x84, "SDecalInfo::mObj offset must be 0x84");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mArmy) == 0x88, "SDecalInfo::mArmy offset must be 0x88");
  SCFA_LAYOUT_ASSERT(offsetof(SDecalInfo, mFidelity) == 0x8C, "SDecalInfo::mFidelity offset must be 0x8C");
  SCFA_LAYOUT_ASSERT(sizeof(SDecalInfo) == 0x90, "SDecalInfo size must be 0x90");

  SCFA_LAYOUT_ASSERT(sizeof(CDecalHandleListNode) == 0x08, "CDecalHandleListNode size must be 0x08");
  SCFA_LAYOUT_ASSERT(sizeof(CDecalHandleList) == 0x08, "CDecalHandleList size must be 0x08");
} // namespace moho
