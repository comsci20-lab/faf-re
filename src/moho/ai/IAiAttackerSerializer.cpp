// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/IAiAttacker.h"
#include "scfa/core/reflection/Reflection.h"

using namespace moho;

namespace
{

} // namespace

namespace moho
{
  void IAiAttacker::MemberDeserialize(
    scfa::ReadArchive* const archive,
    const int,
    const scfa::RRef&
  )
  {
    if (!archive) {
      return;
    }

    void* const broadcasterLane = (static_cast<const void*>(this) != nullptr)
      ? static_cast<void*>(static_cast<Broadcaster<EAiAttackerEvent>*>(this))
      : nullptr;
    scfa::RType* const broadcasterType = scfa::RTypeOf<Broadcaster<EAiAttackerEvent>>();
    SCFA_ASSERT(broadcasterType != nullptr);
    const scfa::RRef ownerRef{};
    archive->Read(broadcasterType, broadcasterLane, ownerRef);
  }

  void IAiAttacker::MemberSerialize(
    scfa::WriteArchive* const archive,
    const int,
    const scfa::RRef&
  ) const
  {
    if (!archive) {
      return;
    }

    const void* const broadcasterLane = (static_cast<const void*>(this) != nullptr)
      ? static_cast<const void*>(static_cast<const Broadcaster<EAiAttackerEvent>*>(this))
      : nullptr;
    scfa::RType* const broadcasterType = scfa::RTypeOf<Broadcaster<EAiAttackerEvent>>();
    SCFA_ASSERT(broadcasterType != nullptr);
    const scfa::RRef ownerRef{};
    archive->Write(broadcasterType, broadcasterLane, ownerRef);
  }
} // namespace moho

namespace moho
{
  struct IAiAttackerSerializer : scfa::SerSaveLoadHelper<IAiAttacker>
  {};
} // namespace moho

namespace
{
  moho::IAiAttackerSerializer gIAiAttackerSerializer;
} // namespace
