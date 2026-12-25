// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SMassInfo.h"

#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/containers/SCoordsVec2.h"

namespace
{
} // namespace

namespace moho
{
  /**
   * Reads the embedded `SCoordsVec2 mPosition` (8 bytes) via reflection-driven `scfa::ReadArchive::Read`
   * against the cached `SCoordsVec2` RType, then reads the trailing `float mVal`.
   */
  void SMassInfo::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (archive == nullptr) {
      return;
    }

    scfa::RType* const coordsType = scfa::RTypeOf<moho::SCoordsVec2>();
    scfa::RRef ownerRef{};
    archive->Read(coordsType, &mPosition, ownerRef);
    archive->ReadFloat(&mVal);
  }

  /**
   * Mirror of `MemberDeserialize`: writes the `SCoordsVec2 mPosition` payload via reflection, then writes the trailing
   * `float mVal`.
   */
  void SMassInfo::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (archive == nullptr) {
      return;
    }

    scfa::RType* const coordsType = scfa::RTypeOf<moho::SCoordsVec2>();
    scfa::RRef ownerRef{};
    archive->Write(coordsType, &mPosition, ownerRef);
    archive->WriteFloat(mVal);
  }
} // namespace moho

namespace moho
{
  struct SMassInfoSerializer : scfa::SerSaveLoadHelper<SMassInfo>
  {};
} // namespace moho

namespace
{
  moho::SMassInfoSerializer gSMassInfoSerializer;
} // namespace
