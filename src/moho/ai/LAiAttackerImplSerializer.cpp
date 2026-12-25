// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/utils/Global.h"
#include "moho/ai/CAiAttackerImpl.h"
#include "moho/ai/LAiAttackerImpl.h"
#include "scfa/core/reflection/Reflection.h"

using namespace moho;

namespace
{

} // namespace

namespace moho
{
  /**
   * Inlined into `scfa::SerSaveLoadHelper<LAiAttackerImpl>::Deserialize`.
   */
  void LAiAttackerImpl::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    scfa::RRef owner{};
    scfa::TrackedPointerInfo& tracked = scfa::ReadRawPointer(archive, owner);
    if (!tracked.object) {
      cImpl = nullptr;
      return;
    }

    scfa::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;

    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, scfa::RTypeOf<CAiAttackerImpl>());
    if (upcast.mObj) {
      cImpl = static_cast<CAiAttackerImpl*>(upcast.mObj);
      return;
    }

    cImpl = static_cast<CAiAttackerImpl*>(tracked.object);
  }

  /**
   * Inlined into `scfa::SerSaveLoadHelper<LAiAttackerImpl>::Serialize`.
   */
  void LAiAttackerImpl::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    const scfa::RRef objectRef = scfa::MakeDerivedRef(cImpl, scfa::RTypeOf<CAiAttackerImpl>());
    scfa::WriteRawPointer(archive, objectRef, scfa::TrackedPointerState::Unowned, scfa::RRef{});
  }
} // namespace moho

namespace moho
{
  struct LAiAttackerImplSerializer : scfa::SerSaveLoadHelper<LAiAttackerImpl>
  {};
} // namespace moho

namespace
{
  moho::LAiAttackerImplSerializer gLAiAttackerImplSerializer;
} // namespace
