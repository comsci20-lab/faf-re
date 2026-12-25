// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/containers/Rect2.h"
#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum ELayer : std::int32_t;
  struct SOCellPos;

  /**
   * goal rectangle payload passed to land/air navigator goal evaluators.
   */
  struct SNavGoal
  {
    union
    {
      struct
      {
        std::int32_t minX;
        std::int32_t minZ;
        std::int32_t maxX;
        std::int32_t maxZ;
        std::int32_t aux0;
        std::int32_t aux1;
        std::int32_t aux2;
        std::int32_t aux3;
        std::int32_t aux4;
      };
      struct
      {
        scfa::Rect2i mPos1;
        scfa::Rect2i mPos2;
        ELayer mLayer;
      };
    };

    SNavGoal() = default;

    /**
     * Builds a one-cell navigation goal rectangle from one map cell coordinate
     * and clears secondary bounds/layer lanes.
     */
    explicit SNavGoal(SOCellPos cellPos) noexcept;

    static scfa::RType* sType;

    /**
     * Loads the first rectangle, secondary rectangle, and layer payload in
     * exact binary archive order.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Stores the first rectangle, secondary rectangle, and layer payload in
     * exact binary archive order.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };

  using SAiNavigatorGoal = SNavGoal;

  /**
   * Owns reflected metadata for `SNavGoal`.
   */
  class SNavGoalTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters the `SNavGoal` RTTI descriptor with the reflection map.
     */
    SNavGoalTypeInfo();

    /**
     * Releases the reflected field and base vector storage.
     */
    ~SNavGoalTypeInfo() override;

    /**
     * Returns the reflected type label for `SNavGoal`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size and finalizes the type.
     */
    void Init() override;
  };

  struct SNavGoalSerializer : scfa::SerSaveLoadHelper<SNavGoal>
  {};

  /**
   * Constructs the static `SNavGoalTypeInfo` instance, which preregisters it.
   */
  void register_SNavGoalTypeInfo();

  /**
   * Forces this translation unit's global `SNavGoalSerializer` instance to link into the reflection bootstrap sequence
   * ahead of default-segment consumers that query SNavGoal RTTI during static initialization.
   */
  void register_SNavGoalSerializer();
} // namespace moho
