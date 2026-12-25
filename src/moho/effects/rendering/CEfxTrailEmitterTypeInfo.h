// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CEfxTrailEmitterTypeInfo final : public scfa::RType
  {
  public:
    ~CEfxTrailEmitterTypeInfo() override;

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
   * Constructs and preregisters startup RTTI metadata for `moho::CEfxTrailEmitter`.
   */
  scfa::RType* register_CEfxTrailEmitterTypeInfo_00();

  /**
   * Registers `CEfxTrailEmitter` RTTI bootstrap and installs process-exit
   * cleanup.
   */
  void register_CEfxTrailEmitterTypeInfo();
} // namespace moho
