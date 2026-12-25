// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "moho/sim/CSimConCommand.h"
#include "moho/sim/CSimConVarInstanceBase.h"

namespace moho
{
  class Sim;
  class CSimConVarInstanceBase;

  class CSimConVarBase : public CSimConCommand
  {
  public:
    /**
     * Initializes one convar definition lane, assigns a unique global convar
     * index.
     */
    CSimConVarBase(bool allowWithoutCheats, const char* name);

    /**
     * Resolves the per-Sim convar instance and forwards command args to instance handler slot.
     */
    int
    Run(Sim* sim, ParsedCommandArgs* commandArgs, moho::math::Vector3f*, CArmyImpl*, EntitySetTemplate<Unit>*) override;

    /**
     * Identity virtual used by base vtable; returns `this`.
     */
    CSimConVarBase* Identity() override;

    /**
     * Allocates and initializes a typed `CSimConVarInstanceBase` for this convar definition.
     */
    virtual CSimConVarInstanceBase* CreateInstance() = 0; // slot 2

    [[nodiscard]] static std::uint32_t AllocateSimConVarIndex() noexcept;

  public:
    std::uint32_t mIndex;
  };

  /**
   * Returns the current process-global sim-convar index counter (number of distinct console variables registered so
   * far). Used by the Sim load- serializer to grow `mSimVars` to full convar count before indexing.
   */
  [[nodiscard]] std::uint32_t GetSimConVarIndexCounter() noexcept;

  template <typename T>
  class TSimConVar : public CSimConVarBase
  {
  public:
    TSimConVar(
      bool allowWithoutCheats,
      const char* name,
      const T& defaultValue
    )
      : CSimConVarBase(allowWithoutCheats, name)
      , mDefaultValue(defaultValue)
    {}

    /**
     * not explicitly specialized like `<bool>`/`<float>` below, so this generic body is what the compiler actually
     * emits for `int`. `T = fa::string` does NOT use this generic body.
     */
    CSimConVarInstanceBase* CreateInstance() override
    {
      auto* const instance = new TSimConVarInstance<T>();
      if (!instance) {
        return nullptr;
      }

      instance->mName = mName;
      instance->mValue = mDefaultValue;
      return instance;
    }

  public:
    T mDefaultValue;
  };

  /**
   * Allocates one bool convar-instance object and seeds its name/default value.
   */
  template <>
  CSimConVarInstanceBase* TSimConVar<bool>::CreateInstance();

  /**
   * Initializes one bool convar definition, assigning convar index and default
   * bool payload lane.
   */
  template <>
  TSimConVar<bool>::TSimConVar(bool allowWithoutCheats, const char* name, const bool& defaultValue);

  /**
   * Allocates one float convar-instance object and seeds its name/default value.
   */
  template <>
  CSimConVarInstanceBase* TSimConVar<float>::CreateInstance();

  /**
   * Allocates one string sim-convar instance and constructs it in place from this convar's name and a copy of its
   * default value.
   */
  template <>
  CSimConVarInstanceBase* TSimConVar<fa::string>::CreateInstance();
} // namespace moho
