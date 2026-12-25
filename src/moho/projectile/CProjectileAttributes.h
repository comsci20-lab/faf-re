// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
  struct SerHelperBase;
} // namespace scfa

namespace moho
{
  struct RProjectileBlueprint;

  /**
   * Address-backed projectile attribute payload used by projectile serialization.
   *
   * Layout from:
   */
  struct CProjectileAttributes
  {
    /**
     * Saves this object's members.
     */
    void MemberSerialize(scfa::WriteArchive* archive, int version, const scfa::RRef& ownerRef) const;

    /**
     * Loads this object's members.
     */
    void MemberDeserialize(scfa::ReadArchive* archive, int version, const scfa::RRef& ownerRef);

    /**
     * Initializes projectile zig-zag/detonation override lanes to unset
     * sentinel values and clears blueprint pointer ownership.
     */
    CProjectileAttributes() noexcept;

    /**
     * Initializes one projectile-attributes payload from a blueprint pointer
     * while keeping zig-zag/detonation override lanes unset.
     */
    explicit CProjectileAttributes(RProjectileBlueprint* blueprint) noexcept;

    RProjectileBlueprint* mBlueprint;
    float mDetonateAboveHeight;
    float mDetonateBelowHeight;
    float mMaxZigZag;
    float mZigZagFrequency;

    static scfa::RType* sType;
  };

  class CProjectileAttributesTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CProjectileAttributes` reflection metadata at startup.
     */
    CProjectileAttributesTypeInfo();

    ~CProjectileAttributesTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs/preregisters `CProjectileAttributesTypeInfo`.
   */
  void register_CProjectileAttributesTypeInfo();
} // namespace moho
