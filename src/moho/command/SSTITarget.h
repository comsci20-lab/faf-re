// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>

#include "moho/ai/EAiTargetType.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  struct SSTITarget
  {
    /**
     * Reads target-kind enum, then conditionally deserializes either entity-id
     * payload or ground-position payload.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes target-kind enum, then conditionally serializes either entity-id
     * payload or ground-position payload.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    EAiTargetType mType;
    union
    {
      std::uint32_t mEntityId; // serialized raw id for AITARGET_Entity
      std::uint32_t mEnt;      // legacy alias used by callsites
    };
    moho::math::Vector3f mPos;
  };

  /**
   * `EntIdTypeInfo::Init` sets `size_ = 4`, so the class holds exactly one
   * 32-bit id.
   *
   * The engine-wide `typedef int32_t EntId` in Entity.h / Sim.h / IUnit.h is an
   * interim model of the same 4-byte value; converting those 324 call sites to
   * this class is separate work. Until then this type exists so the descriptor
   * has somewhere correct to register.
   */
  class EntIdValue final
  {
  public:
    constexpr EntIdValue() noexcept = default;
    constexpr explicit EntIdValue(
      std::int32_t value
    ) noexcept
      : mValue(value)
    {}

    [[nodiscard]] constexpr std::int32_t Value() const noexcept
    {
      return mValue;
    }

  private:
    std::int32_t mValue = 0;
  };

  /**
   * Constructs/preregisters RTTI metadata for `EntId`.
   */
  [[nodiscard]] scfa::RType* preregister_EntIdTypeInfo();

  /**
   * Constructs/preregisters RTTI metadata for `SSTITarget`.
   */
  [[nodiscard]] scfa::RType* preregister_SSTITargetTypeInfo();
} // namespace moho
