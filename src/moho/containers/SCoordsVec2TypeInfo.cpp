// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/containers/SCoordsVec2.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{

} // namespace

namespace moho
{
  scfa::RType* SCoordsVec2::sType = nullptr;

  /**
   * Preregisters the `SCoordsVec2` RTTI descriptor with the reflection map.
   */
  SCoordsVec2TypeInfo::SCoordsVec2TypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SCoordsVec2), this);
  }

  /**
   * Releases the reflected field and base vector storage.
   */
  SCoordsVec2TypeInfo::~SCoordsVec2TypeInfo() = default;

  /**
   * Returns the reflected type label for `SCoordsVec2`.
   */
  const char* SCoordsVec2TypeInfo::GetName() const
  {
    return "SCoordsVec2";
  }

  /**
   * Sets the reflected size and finalizes the type.
   */
  void SCoordsVec2TypeInfo::Init()
  {
    size_ = sizeof(SCoordsVec2);
    scfa::RType::Init();
    Finish();
  }

  void SCoordsVec2::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadFloat(&x);
    archive->ReadFloat(&z);
  }

  void SCoordsVec2::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteFloat(x);
    archive->WriteFloat(z);
  }

  /**
   * Constructs the static `SCoordsVec2TypeInfo` instance.
   */
  void register_SCoordsVec2TypeInfo()
  {
    static SCoordsVec2TypeInfo sInstance;
  }
} // namespace moho

namespace
{
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SCoordsVec2TypeInfo_ae87f1,
  moho::register_SCoordsVec2TypeInfo
)

namespace moho
{
  struct SCoordsVec2Serializer : scfa::SerSaveLoadHelper<SCoordsVec2>
  {};
} // namespace moho

namespace
{
  moho::SCoordsVec2Serializer gSCoordsVec2Serializer;
} // namespace
