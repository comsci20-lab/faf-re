// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <cstddef>
#include "gpg/core/reflection/Reflection.h"

namespace gpg
{
  class RTypeTypeInfo final : public gpg::RType
  {
  public:
    /** Address: 0x008E0580 */
    RTypeTypeInfo();
    /** Address: 0x008E0600 */
    ~RTypeTypeInfo() override;
    /** Address: 0x008E05F0 */
    [[nodiscard]] const char* GetName() const override;
    /** Address: 0x008E1560 */
    void Init() override;

    /**
     * Address: 0x008E09C0 (FUN_008E09C0, gpg::RTypeTypeInfo::AddBase_RObject)
     *
     * What it does:
     * Registers `RObject` as `RType`'s reflected base at offset 0.
     */
    static void AddBase_RObject(gpg::RType* typeInfo);
  };

  SCFA_LAYOUT_ASSERT(sizeof(RTypeTypeInfo) == 0x64, "RTypeTypeInfo size must be 0x64");

  /** Address: 0x00BE9980 */
  void register_RTypeTypeInfoStartup();
} // namespace gpg
