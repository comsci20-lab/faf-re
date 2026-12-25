// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace scfa
{
  class RType;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  struct REntityBlueprint;

  struct SSTIEntityConstantData
  {
    /**
     * Deserializes entity id, unowned entity-blueprint pointer, and creation tick.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes entity id, unowned entity-blueprint pointer, and creation tick.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    std::int32_t mEntityId;
    REntityBlueprint* mBlueprint;
    std::uint32_t mTickCreated;
  };

  /**
   * Constructs/preregisters RTTI metadata for `SSTIEntityConstantData`.
   */
  [[nodiscard]] scfa::RType* preregister_SSTIEntityConstantDataTypeInfo();
} // namespace moho
