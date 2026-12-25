// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiPathNavigator;

  class CAiPathNavigatorTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `CAiPathNavigator` RTTI for this type-info helper.
     */
    CAiPathNavigatorTypeInfo();

    ~CAiPathNavigatorTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;

    static void __stdcall AddBase_Listener_NavPath(scfa::RType* typeInfo);

    /**
     * Allocates one `CAiPathNavigator` and returns a reflection reference to
     * the constructed object.
     */
    static scfa::RRef NewRef();

    /**
     * Constructs one `CAiPathNavigator` in caller-provided storage and returns
     * a reflection reference to it.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the `CAiPathNavigatorTypeInfo` startup owner and installs
   * process-exit cleanup.
   */
  void register_CAiPathNavigatorTypeInfo();
} // namespace moho
