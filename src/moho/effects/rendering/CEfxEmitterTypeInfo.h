// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection TypeInfo descriptor for `moho::CEfxEmitter`.
   * Inherits `scfa::RType` and registers lifetime/reflection
   * callbacks for the emitter effect type.
   */
  class CEfxEmitterTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters RTTI ownership for `CEfxEmitter`.
     */
    CEfxEmitterTypeInfo();

    /**
     * Releases reflected base/field vectors for `CEfxEmitterTypeInfo`.
     */
    ~CEfxEmitterTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;

  private:
    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);

    static void AddBase_CEffectImpl(scfa::RType* typeInfo);
  };

  /**
   * Constructs and preregisters startup RTTI metadata for `moho::CEfxEmitter`.
   */
  scfa::RType* register_CEfxEmitterTypeInfo_00();

  /**
   * Registers `CEfxEmitter` RTTI bootstrap and installs process-exit cleanup.
   */
  void register_CEfxEmitterTypeInfoStartup();
} // namespace moho
