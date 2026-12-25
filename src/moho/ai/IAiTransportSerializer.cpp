// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/IAiTransport.h"
#include "scfa/core/reflection/Reflection.h"

using namespace moho;

namespace
{

} // namespace

namespace moho
{
  /**
   * Loads the `Broadcaster<EAiTransportEvent>` base.
   */
  void IAiTransport::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->Read(
      scfa::RTypeOf<moho::Broadcaster<moho::EAiTransportEvent>>(),
      static_cast<Broadcaster<EAiTransportEvent>*>(this),
      scfa::RRef{}
    );
  }

  /**
   * Saves the `Broadcaster<EAiTransportEvent>` base.
   */
  void IAiTransport::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->Write(
      scfa::RTypeOf<moho::Broadcaster<moho::EAiTransportEvent>>(),
      static_cast<const Broadcaster<EAiTransportEvent>*>(this),
      scfa::RRef{}
    );
  }
} // namespace moho

namespace moho
{
  struct IAiTransportSerializer : scfa::SerSaveLoadHelper<IAiTransport>
  {};
} // namespace moho

namespace
{
  moho::IAiTransportSerializer gIAiTransportSerializer;
} // namespace
