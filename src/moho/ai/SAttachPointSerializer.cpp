// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstdint>
#include <cstdlib>
#include <typeinfo>

#include "moho/ai/CAiTransportImpl.h"
#include "scfa/core/reflection/Reflection.h"

using namespace moho;

namespace
{

} // namespace

namespace moho
{
  /**
   * Deserializes one `SAttachPoint` payload lane (`index`, `localPos`,
   * `distSq`) from the archive.
   */
  void SAttachPoint::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadUInt(&index);

    const scfa::RRef ownerRef{};
    scfa::RType* const vectorType = scfa::RTypeOf<moho::math::Vector3<float>>();
    SCFA_ASSERT(vectorType != nullptr);
    archive->Read(vectorType, &localPos, ownerRef);

    archive->ReadFloat(&distSq);
  }

  /**
   * Serializes one `SAttachPoint` payload lane (`index`, `localPos`,
   * `distSq`) into the archive.
   */
  void SAttachPoint::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteUInt(index);

    const scfa::RRef ownerRef{};
    scfa::RType* const vectorType = scfa::RTypeOf<moho::math::Vector3<float>>();
    SCFA_ASSERT(vectorType != nullptr);
    archive->Write(vectorType, &localPos, ownerRef);

    archive->WriteFloat(distSq);
  }
} // namespace moho

namespace moho
{
  struct SAttachPointSerializer : scfa::SerSaveLoadHelper<SAttachPoint>
  {};
} // namespace moho

namespace
{
  moho::SAttachPointSerializer gSAttachPointSerializer;
} // namespace
