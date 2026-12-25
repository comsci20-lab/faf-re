// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum class EUIActionType : std::int32_t
  {
    None = 0,
    Command = 1,
    Build = 2,
    BuildAnchored = 3,
    Select = 4,
    EditGraphDrag = 5,
    Cancel = 7,
  };

  class EUIActionTypeTypeInfo final : public scfa::REnumType
  {
  public:
    EUIActionTypeTypeInfo();
    ~EUIActionTypeTypeInfo() override;
    [[nodiscard]] const char* GetName() const override;
    void Init() override;

  private:
    static void AddEnums(scfa::REnumType* enumType);
  };

  /**
   * Constructs the `EUIActionType` enum type-info object.
   */
  void register_EUIActionTypeTypeInfoStartup();
} // namespace moho
