// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "platform/NanSign.h"

namespace moho
{
  struct SCoordsVec2
  {
    static scfa::RType* sType;

    /**
     * Reads `x`, `z`. Inlined into
     * `scfa::SerSaveLoadHelper<SCoordsVec2>::Deserialize`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes `x`, `z`. Inlined into
     * `scfa::SerSaveLoadHelper<SCoordsVec2>::Serialize`.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    float x;
    float z;
  };

  /**
   * Owns reflected metadata for `SCoordsVec2`.
   */
  class SCoordsVec2TypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters the `SCoordsVec2` RTTI descriptor with the reflection map.
     */
    SCoordsVec2TypeInfo();

    /**
     * Releases the reflected field and base vector storage.
     */
    ~SCoordsVec2TypeInfo() override;

    /**
     * Returns the reflected type label for `SCoordsVec2`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size and finalizes the type.
     */
    void Init() override;
  };

  /**
   * Constructs the static `SCoordsVec2TypeInfo` instance.
   */
  void register_SCoordsVec2TypeInfo();
} // namespace moho

// What a sum, a file or a message takes of it is turned word by word (platform/NanSign.h).
template <>
inline constexpr bool platform::kFloatsAlone<moho::SCoordsVec2> = true;
