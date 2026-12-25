// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/WeakPtr.h"

namespace moho
{
  class CTaskThread;

  template <class T>
  class RWeakPtrType;

  struct WeakPtr_CTaskThread
  {
    /**
     * Loads one weak-pointer lane targeting `CTaskThread` and rebinds the
     * intrusive weak owner-link state.
     */
    static void Deserialize(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Saves one weak-pointer lane targeting `CTaskThread` as an unowned tracked
     * pointer record.
     */
    static void Serialize(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
  };

  /**
   * Rebinds one `WeakPtr<CTaskThread>` node to the intrusive owner-link chain
   * of `thread` and returns the updated weak node.
   */
  [[nodiscard]] WeakPtr<CTaskThread>* RelinkWeakPtrCTaskThread(WeakPtr<CTaskThread>* weak, CTaskThread* thread);

  template <>
  class RWeakPtrType<CTaskThread> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RWeakPtrType() override;

    RWeakPtrType();

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    [[nodiscard]] const scfa::RIndexed* IsPointer() const override;

    void Init() override;

    [[nodiscard]] scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    [[nodiscard]] size_t GetCount(void* obj) const override;
  };

  /**
   * Materializes the startup weak-pointer reflection descriptor for
   * `WeakPtr<CTaskThread>`.
   */
  void register_RWeakPtrType_CTaskThread();
} // namespace moho
