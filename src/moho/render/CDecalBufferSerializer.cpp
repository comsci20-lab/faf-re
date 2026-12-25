// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/CDecalBufferSerializer.h"

#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "moho/render/CDecalBuffer.h"
#include "moho/render/CDecalHandle.h"
#include "moho/sim/IdPool.h"
#include "moho/sim/Sim.h"
#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  // Defined in scfa/core/containers/ArchiveSerialization.cpp; builds one reflected
  // reference for a `moho::Sim*` while preserving derived runtime type.
} // namespace scfa

namespace
{

} // namespace

namespace moho
{
  /**
   * Walks the intrusive `CDecalHandle` list (head node, node link inside each handle) and writes
   * each live handle as an owned tracked pointer, matching the traversal used by `CreateHandle`/`DestroyHandle`.
   */
  void WriteDecalHandles(
    const CDecalBuffer* const buf,
    scfa::WriteArchive* const ar
  )
  {
    const auto* const listHead = static_cast<const CDecalHandleListNode*>(&buf->mHandleListHead);

    for (CDecalHandleListNode* node = buf->mHandleListHead.mNext; node != listHead; node = node->mNext) {
      CDecalHandle* const handle = (node != nullptr) ? CDecalHandle::FromListNode(node) : nullptr;

      ar->WritePointer<moho::CDecalHandle>(handle, scfa::TrackedPointerState::Owned, scfa::RRef{});
    }

    ar->WritePointer<moho::CDecalHandle*>(nullptr, scfa::TrackedPointerState::Owned, scfa::RRef{});
  }

  /**
   * Load body for one `CDecalBuffer`: reads the owning `Sim` as a tracked pointer, the `IdPool` sub-object
   * via reflection with a lazily-resolved `RType`, then the owned decal-handle list.
   */
  void CDecalBuffer::MemberDeserialize(
    scfa::ReadArchive* const ar
  )
  {
    const scfa::RRef simRef{};
    (void)ar->ReadPointer(&mSim, &simRef);

    ar->Read(scfa::RTypeOf<moho::IdPool>(), &mPool, scfa::RRef{});

    ReadDecalHandles(ar);
  }

  /**
   * Save body for one `CDecalBuffer`: writes the owning `Sim` as an unowned tracked pointer, the `IdPool`
   * sub-object via reflection with a lazily-resolved `RType`, then the owned decal-handle list.
   */
  void CDecalBuffer::MemberSerialize(
    scfa::WriteArchive* const ar
  ) const
  {
    ar->WritePointer<moho::Sim>(mSim, scfa::TrackedPointerState::Unowned, scfa::RRef{});

    ar->Write(scfa::RTypeOf<moho::IdPool>(), &mPool, scfa::RRef{});

    WriteDecalHandles(this, ar);
  }
} // namespace moho

namespace moho
{
  struct CDecalBufferSerializer : scfa::SerSaveLoadHelper<CDecalBuffer>
  {};
} // namespace moho

namespace
{
  moho::CDecalBufferSerializer gCDecalBufferSerializer;
} // namespace
