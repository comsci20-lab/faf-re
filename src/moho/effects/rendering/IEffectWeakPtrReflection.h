// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/WeakPtr.h"

namespace moho
{
  class IEffect;

  /**
   * Rebinds one `WeakPtr<IEffect>` node to a new owner-link slot and relinks
   * it at the head of the destination owner's intrusive weak chain.
   */
  [[nodiscard]] WeakPtr<IEffect>* RelinkWeakPtrIEffect(WeakPtr<IEffect>* weak, IEffect* effect) noexcept;

  struct WeakPtr_IEffect
  {
    /**
     * Deserializes one `WeakPtr<IEffect>` payload from a tracked pointer lane.
     */
    static void Deserialize(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Serializes one `WeakPtr<IEffect>` payload as an unowned tracked pointer.
     */
    static void Serialize(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
  };

  template <class T>
  class RWeakPtrType;

  template <>
  class RWeakPtrType<IEffect> final : public scfa::RType, public scfa::RIndexed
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
   * Constructs/preregisters RTTI for `WeakPtr<IEffect>`.
   */
  [[nodiscard]] scfa::RType* register_WeakPtr_IEffect_Type_00();

  /**
   * Registers `WeakPtr<IEffect>` reflection and installs process-exit teardown.
   */
  void register_WeakPtr_IEffect_Type();
} // namespace moho
