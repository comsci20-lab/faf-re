// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CMauiCursorTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Pre-registers the reflected `CMauiCursor` descriptor.
     */
    CMauiCursorTypeInfo();

    ~CMauiCursorTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs the `CMauiCursor` type-info object.
   */
  void register_CMauiCursorTypeInfoStartup();
} // namespace moho
