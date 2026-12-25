// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/WeakPtr.h"

namespace moho
{
  class CUnitCommand;

  struct WeakPtr_CUnitCommand
  {
    /**
     * Deserializes one `WeakPtr<CUnitCommand>` payload from a tracked pointer.
     */
    static void Deserialize(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Serializes one `WeakPtr<CUnitCommand>` payload as an unowned tracked pointer.
     */
    static void Serialize(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
  };

  template <class T>
  class RWeakPtrType;

  template <>
  class RWeakPtrType<CUnitCommand> final : public scfa::RType, public scfa::RIndexed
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
   * Constructs/preregisters RTTI for `WeakPtr<CUnitCommand>`.
   */
  [[nodiscard]] scfa::RType* register_WeakPtr_CUnitCommand_Type_00();

  /**
   * Registers `WeakPtr<CUnitCommand>` reflection.
   */
  void register_WeakPtr_CUnitCommand_Type();
} // namespace moho

namespace scfa
{
  template <class T>
  class RVectorType;

  template <>
  class RVectorType<moho::WeakPtr<moho::CUnitCommand>> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RVectorType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa

namespace moho
{
  /**
   * Constructs/preregisters RTTI for `vector<WeakPtr<CUnitCommand>>`.
   */
  [[nodiscard]] scfa::RType* register_WeakPtr_CUnitCommand_VectorType_00();

  /**
   * Registers `vector<WeakPtr<CUnitCommand>>` reflection.
   */
  void register_WeakPtr_CUnitCommand_VectorType();
} // namespace moho
