// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class REmitterBlueprintCurveTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `REmitterBlueprintCurve`.
     */
    REmitterBlueprintCurveTypeInfo();

    ~REmitterBlueprintCurveTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets curve type metadata, binds object lifetime callbacks, and publishes
     * `XRange`/`Keys` reflection fields.
     */
    void Init() override;

    /**
     * Constructs one `REmitterBlueprintCurve` in caller-provided storage and
     * returns a typed reflection reference for that object.
     */
    static scfa::RRef CtrRef(void* objectStorage);

  private:
    static void AddBaseRObject(scfa::RType* typeInfo);

    static void AddFields(scfa::RType* typeInfo);
  };

  class REmitterCurveKeyTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `REmitterCurveKey`.
     */
    REmitterCurveKeyTypeInfo();

    ~REmitterCurveKeyTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets curve-key metadata, binds object lifetime callbacks, and publishes
     * `x/y/z` reflection fields.
     */
    void Init() override;

  private:
    static void AddBaseRObject(scfa::RType* typeInfo);

    static void AddFields(scfa::RType* typeInfo);
  };

  void register_REmitterBlueprintCurveTypeInfo();

  void register_REmitterCurveKeyTypeInfo();

  /**
   * Constructs/preregisters RTTI for `vector<REmitterCurveKey>`.
   */
  scfa::RType* preregister_VectorREmitterCurveKeyType();

  /**
   * Registers `vector<REmitterCurveKey>` reflection and installs `atexit`
   * teardown.
   */
  void register_VectorREmitterCurveKeyType();
} // namespace moho
