// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/particles/SWorldParticle.h"

namespace moho
{
  /**
   * Constructs and preregisters reflection metadata for `SWorldParticle::BlendMode`.
   */
  class SWorldParticle_BlendModeTypeInfo final : public scfa::REnumType
  {
  public:
    SWorldParticle_BlendModeTypeInfo();

    ~SWorldParticle_BlendModeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs and preregisters the cached `SWorldParticle::BlendMode` reflection descriptor.
   */
  void register_SWorldParticle_BlendModeTypeInfo();

  /**
   * Constructs and preregisters reflection metadata for `SWorldParticle::ZMode`.
   */
  class SWorldParticle_ZModeTypeInfo final : public scfa::REnumType
  {
  public:
    SWorldParticle_ZModeTypeInfo();

    ~SWorldParticle_ZModeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs and preregisters the cached `SWorldParticle::ZMode` reflection descriptor.
   */
  void register_SWorldParticle_ZModeTypeInfo();

  /**
   * Constructs and preregisters reflection metadata for `SWorldParticle`.
   */
  class SWorldParticleTypeInfo final : public scfa::RType
  {
  public:
    SWorldParticleTypeInfo();

    ~SWorldParticleTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs and preregisters the cached `SWorldParticle` reflection descriptor.
   */
  void register_SWorldParticleTypeInfo();
} // namespace moho
