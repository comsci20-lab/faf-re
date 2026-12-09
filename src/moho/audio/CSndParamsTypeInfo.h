// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "gpg/core/reflection/Reflection.h"

namespace moho
{
  class CSndParamsTypeInfo final : public gpg::RType
  {
  public:
    /**
     * Address: 0x004E0600 (FUN_004E0600)
     *
     * What it does:
     * Constructs and preregisters `CSndParams` reflection type metadata.
     */
    CSndParamsTypeInfo();

    /**
     * Address: 0x004E0690 (FUN_004E0690, Moho::CSndParamsTypeInfo::dtr)
     */
    ~CSndParamsTypeInfo() override;

    /**
     * Address: 0x004E0680 (FUN_004E0680, Moho::CSndParamsTypeInfo::GetName)
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Address: 0x004E0660 (FUN_004E0660, Moho::CSndParamsTypeInfo::Init)
     */
    void Init() override;
  };

  /**
   * Address: 0x00BC69A0 (FUN_00BC69A0, register_CSndParamsTypeInfo)
   */
  void register_CSndParamsTypeInfo();

  SCFA_LAYOUT_ASSERT(sizeof(CSndParamsTypeInfo) == 0x64, "CSndParamsTypeInfo size must be 0x64");
} // namespace moho
