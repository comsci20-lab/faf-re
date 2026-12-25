// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SOCellPos.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  [[nodiscard]] moho::SOCellPosTypeInfo* AcquireSOCellPosTypeInfo()
  {
    static moho::SOCellPosTypeInfo sInstance;
    return &sInstance;
  }

} // namespace

namespace moho
{
  scfa::RType* SOCellPos::sType = nullptr;

  /**
   * Writes the canonical invalid cell-position sentinel (`x = z = 0x8000`).
   */
  [[nodiscard]] SOCellPos* InitializeInvalidSOCellPos(
    SOCellPos* const result
  ) noexcept
  {
    result->x = static_cast<std::int16_t>(0x8000);
    result->z = static_cast<std::int16_t>(0x8000);
    return result;
  }

  /**
   * Returns whether two cell-position lanes carry identical `(x, z)` values.
   */
  bool operator==(
    const SOCellPos& lhs,
    const SOCellPos& rhs
  ) noexcept
  {
    return lhs.x == rhs.x && lhs.z == rhs.z;
  }

  /**
   * Preregisters the `SOCellPos` RTTI descriptor with the reflection map.
   */
  SOCellPosTypeInfo::SOCellPosTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SOCellPos), this);
  }

  /**
   * Releases the reflected field and base vector storage. The vtable-slot body
   * is identical to `scfa::RType`'s teardown and is cited there (Reflection.h).
   */
  SOCellPosTypeInfo::~SOCellPosTypeInfo() = default;

  /**
   * Returns the reflected type label for `SOCellPos`.
   */
  const char* SOCellPosTypeInfo::GetName() const
  {
    return "SOCellPos";
  }

  /**
   * Sets the reflected size and finalizes the type.
   */
  void SOCellPosTypeInfo::Init()
  {
    size_ = sizeof(SOCellPos);
    scfa::RType::Init();
    Finish();
  }

  void SOCellPos::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadShort(&x);
    archive->ReadShort(&z);
  }

  void SOCellPos::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteShort(x);
    archive->WriteShort(z);
  }

  /**
   * Lazily initializes one process-static invalid cell position
   * (`x = z = 0x8000`) and returns it by reference.
   */
  template <>
  const SOCellPos& Invalid<SOCellPos>()
  {
    static SOCellPos invalidCellPos{};
    static bool initialized = false;
    if (!initialized) {
      (void)InitializeInvalidSOCellPos(&invalidCellPos);
      initialized = true;
    }

    return invalidCellPos;
  }

  /**
   * Constructs the static `SOCellPosTypeInfo` instance, which preregisters it.
   */
  void register_SOCellPosTypeInfo()
  {
    (void)AcquireSOCellPosTypeInfo();
  }

} // namespace moho

namespace
{
  struct SOCellPosTypeInfoBootstrap
  {
    SOCellPosTypeInfoBootstrap()
    {
      (void)moho::register_SOCellPosTypeInfo();
    }
  };

  [[maybe_unused]] SOCellPosTypeInfoBootstrap gSOCellPosTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SOCellPosTypeInfo_9a89ee,
  moho::register_SOCellPosTypeInfo
)

namespace moho
{
  struct SOCellPosSerializer : scfa::SerSaveLoadHelper<SOCellPos>
  {};
} // namespace moho

namespace
{
  moho::SOCellPosSerializer gSOCellPosSerializer;
} // namespace
