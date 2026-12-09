// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <cstddef>
#include <cstdint>

#include "gpg/core/reflection/Reflection.h"

namespace moho
{
  enum EFormationdStatus : std::int32_t
  {
    FORMATIONSTATUS_FormationUpdated = 0,
    FORMATIONSTATUS_FormationAtGoal = 1,
  };

  SCFA_LAYOUT_ASSERT(sizeof(EFormationdStatus) == 0x4, "EFormationdStatus size must be 0x4");

  class EFormationdStatusTypeInfo final : public gpg::REnumType
  {
  public:
    /**
     * Address: 0x00566090 (FUN_00566090, Moho::EFormationdStatusTypeInfo::EFormationdStatusTypeInfo)
     *
     * What it does:
     * Preregisters the enum type descriptor for `EFormationdStatus` with the reflection registry.
     */
    EFormationdStatusTypeInfo();

    /**
     * Address: 0x00566150 (FUN_00566150, Moho::EFormationdStatusTypeInfo::dtr)
     */
    ~EFormationdStatusTypeInfo() override;

    /**
     * Address: 0x00566140 (FUN_00566140, Moho::EFormationdStatusTypeInfo::GetName)
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Address: 0x005660F0 (FUN_005660F0, Moho::EFormationdStatusTypeInfo::Init)
     */
    void Init() override;

  private:
    /**
     * Address: 0x00566180 (FUN_00566180, Moho::EFormationdStatusTypeInfo::AddEnums)
     */
    void AddEnums();
  };

  SCFA_LAYOUT_ASSERT(sizeof(EFormationdStatusTypeInfo) == 0x78, "EFormationdStatusTypeInfo size must be 0x78");
  /**
   * Address: 0x00BCAA80 (FUN_00BCAA80, sub_BCAA80)
   *
   * What it does:
   * Constructs and pre-registers the EFormationdStatus enum descriptor.
   */
  void register_EFormationdStatusTypeInfo();
} // namespace moho
