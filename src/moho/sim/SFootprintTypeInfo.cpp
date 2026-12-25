// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SFootprintTypeInfo.h"

#include <cstdlib>
#include <cstring>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/sim/SFootprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  [[nodiscard]] moho::SFootprintTypeInfo* AcquireSFootprintTypeInfo()
  {
    static moho::SFootprintTypeInfo sInstance;
    return &sInstance;
  }
} // namespace

namespace moho
{
  scfa::RType* SFootprint::sType = nullptr;

  /**
   * Preregisters the `SFootprint` RTTI descriptor with the reflection map.
   */
  SFootprintTypeInfo::SFootprintTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SFootprint), this);
  }

  /**
   * Releases the reflected field and base vector storage.
   */
  SFootprintTypeInfo::~SFootprintTypeInfo() = default;

  /**
   * Returns the reflected type label for `SFootprint`.
   */
  const char* SFootprintTypeInfo::GetName() const
  {
    return "SFootprint";
  }

  /**
   * Sets the reflected size, installs field metadata, and finalizes the type.
   */
  void SFootprintTypeInfo::Init()
  {
    size_ = sizeof(SFootprint);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  /**
   * Registers reflected lanes for all `SFootprint` members in binary order.
   */
  void SFootprintTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    SCFA_ASSERT(typeInfo != nullptr);
    SCFA_ASSERT(!typeInfo->initFinished_);
    typeInfo->AddField<unsigned char>("SizeX", offsetof(SFootprint, mSizeX));
    typeInfo->AddField<unsigned char>("SizeZ", offsetof(SFootprint, mSizeZ));
    typeInfo->AddField<float>("MaxSlope", offsetof(SFootprint, mMaxSlope));
    typeInfo->AddField<float>("MinWaterDepth", offsetof(SFootprint, mMinWaterDepth));
    typeInfo->AddField<unsigned char>("OccupancyCaps", offsetof(SFootprint, mOccupancyCaps));
    typeInfo->AddField<unsigned char>("Flags", offsetof(SFootprint, mFlags));
  }

  /**
   * Loads the footprint fields in the exact binary archive order.
   */
  void SFootprint::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    archive->ReadUByte(&mSizeX);
    archive->ReadUByte(&mSizeZ);
    archive->ReadFloat(&mMaxSlope);
    archive->ReadFloat(&mMinWaterDepth);
    {
      unsigned char value{};
      archive->ReadUByte(&value);
      mOccupancyCaps = static_cast<decltype(mOccupancyCaps)>(value);
    }
    {
      unsigned char value{};
      archive->ReadUByte(&value);
      mFlags = static_cast<decltype(mFlags)>(value);
    }
  }

  /**
   * Writes the footprint fields in the exact binary archive order.
   */
  void SFootprint::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    archive->WriteUByte(mSizeX);
    archive->WriteUByte(mSizeZ);
    archive->WriteFloat(mMaxSlope);
    archive->WriteFloat(mMinWaterDepth);
    archive->WriteUByte(static_cast<unsigned char>(mOccupancyCaps));
    archive->WriteUByte(static_cast<unsigned char>(mFlags));
  }

  /**
   * Constructs the static `SFootprintTypeInfo` instance, which preregisters it.
   */
  void register_SFootprintTypeInfo()
  {
    (void)AcquireSFootprintTypeInfo();
  }

} // namespace moho

namespace
{
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SFootprintTypeInfo_d68759,
  moho::register_SFootprintTypeInfo
)

namespace moho
{
  struct SFootprintSerializer : scfa::SerSaveLoadHelper<SFootprint>
  {};
} // namespace moho

namespace
{
  moho::SFootprintSerializer gSFootprintSerializer;
} // namespace
