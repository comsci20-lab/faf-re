// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/WeakPtr.h"

namespace moho
{
  class UnitWeapon;

  struct WeakPtr_UnitWeapon
  {
    /**
     * Deserializes one `WeakPtr<UnitWeapon>` payload from a tracked pointer lane.
     */
    static void Deserialize(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Serializes one `WeakPtr<UnitWeapon>` payload as an unowned tracked pointer.
     */
    static void Serialize(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
  };

  template <class T>
  class RWeakPtrType;

  template <>
  class RWeakPtrType<UnitWeapon> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    [[nodiscard]] const scfa::RIndexed* IsPointer() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;
  };

  /**
   * Constructs/preregisters RTTI for `WeakPtr<UnitWeapon>`.
   */
  [[nodiscard]] scfa::RType* register_WeakPtr_UnitWeapon_Type_00();

  /**
   * Registers `WeakPtr<UnitWeapon>` reflection.
   */
  void register_WeakPtr_UnitWeapon_Type();
} // namespace moho
