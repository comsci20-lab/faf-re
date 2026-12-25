// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include "moho/audio/SAudioRequest.h"
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/audio/CSndParams.h"
#include "moho/audio/HSound.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{

} // namespace

namespace moho
{
  void SAudioRequest::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    const scfa::RRef ownerRef{};
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &position, ownerRef);
    {
      int value{};
      archive->ReadInt(&value);
      layer = static_cast<decltype(layer)>(value);
    }
    (void)archive->ReadPointer(&params, &ownerRef);
    (void)archive->ReadPointer(&sound, &ownerRef);
  }

  void SAudioRequest::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    const scfa::RRef ownerRef{};
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &position, ownerRef);
    archive->WriteInt(static_cast<int>(layer));

    archive->WritePointer<moho::CSndParams>(params, scfa::TrackedPointerState::Unowned, ownerRef);

    archive->WritePointer<moho::HSound>(sound, scfa::TrackedPointerState::Unowned, ownerRef);
  }

} // namespace moho

namespace moho
{
  struct SAudioRequestSerializer : scfa::SerSaveLoadHelper<SAudioRequest>
  {};
} // namespace moho

namespace
{
  moho::SAudioRequestSerializer gSAudioRequestSerializer;
} // namespace
