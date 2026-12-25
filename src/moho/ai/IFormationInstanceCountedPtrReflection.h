// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/ai/IFormationInstance.h"
#include "moho/misc/CountedObject.h"

namespace scfa
{
  /**
   * Builds a reflected reference for `IFormationInstance*`, normalizing to the
   * runtime-derived owner type and adjusting the base subobject pointer.
   */
  RRef* RRef_IFormationInstance(RRef* out, moho::IFormationInstance* value);
} // namespace scfa

namespace moho
{
  template <class T>
  class RCountedPtrType;

  template <>
  class RCountedPtrType<moho::IFormationInstance> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    /**
     * Constructs and preregisters the reflected descriptor for `CountedPtr<IFormationInstance>`.
     */
    RCountedPtrType();

    ~RCountedPtrType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    [[nodiscard]] const scfa::RIndexed* IsPointer() const override;

    /**
     * Binds the shared-pointer serializer callbacks and reflected size metadata.
     */
    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
  };

  /**
   * Ensures the counted-pointer descriptor is constructed.
   */
  void register_IFormationInstanceCountedPtrReflection();
} // namespace moho
