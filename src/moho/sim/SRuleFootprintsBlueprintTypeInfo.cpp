// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SRuleFootprintsBlueprint.h"

#include <cstddef>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  class SRuleFootprintsBlueprintTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Destroys reflected field/base storage through the inherited `scfa::RType`
     * teardown lane.
     */
    ~SRuleFootprintsBlueprintTypeInfo() override;

    /**
     * Returns the RTTI label for `SRuleFootprintsBlueprint`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Registers the reflected `Footprints` list member and finalizes the type
     * descriptor.
     */
    void Init() override;

    /**
     * Reflects the `Footprints` list: a tail jump into its `AddField`.
     */
    static scfa::RField* AddFields(scfa::RType* typeInfo);
  };

  /**
   * Returns the RTTI label for `SRuleFootprintsBlueprint`.
   */
  const char* SRuleFootprintsBlueprintTypeInfo::GetName() const
  {
    return "SRuleFootprintsBlueprint";
  }

  /**
   * Registers the reflected `Footprints` list member and finalizes the type
   * descriptor.
   */
  void SRuleFootprintsBlueprintTypeInfo::Init()
  {
    size_ = sizeof(moho::SRuleFootprintsBlueprint);
    scfa::RType::Init();
    (void)AddFields(this);
    Finish();
  }

  /**
   * Reflects the `Footprints` list: a tail jump into its `AddField`.
   */
  scfa::RField* SRuleFootprintsBlueprintTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    return typeInfo->AddField<fa::list<moho::SNamedFootprint>>(
      "Footprints", offsetof(moho::SRuleFootprintsBlueprint, mFootprints)
    );
  }

  /**
   * Destroys reflected field/base storage through the inherited `scfa::RType`
   * teardown lane.
   */
  SRuleFootprintsBlueprintTypeInfo::~SRuleFootprintsBlueprintTypeInfo() = default;

  bool gSRuleFootprintsBlueprintTypeInfoPreregistered = false;

  [[nodiscard]] SRuleFootprintsBlueprintTypeInfo* AcquireSRuleFootprintsBlueprintTypeInfo()
  {
    static SRuleFootprintsBlueprintTypeInfo sInstance;
    return &sInstance;
  }

  struct SRuleFootprintsBlueprintTypeInfoBootstrap
  {
    SRuleFootprintsBlueprintTypeInfoBootstrap()
    {
      (void)moho::register_SRuleFootprintsBlueprintTypeInfoStartup();
    }
  };

  [[maybe_unused]] SRuleFootprintsBlueprintTypeInfoBootstrap gSRuleFootprintsBlueprintTypeInfoBootstrap;
} // namespace

namespace moho
{
  scfa::RType* SRuleFootprintsBlueprint::sType = nullptr;

  /**
   * Constructs and preregisters startup RTTI storage for `SRuleFootprintsBlueprint`.
   */
  scfa::RType* preregister_SRuleFootprintsBlueprintTypeInfo()
  {
    scfa::RType* const typeInfo = AcquireSRuleFootprintsBlueprintTypeInfo();
    SRuleFootprintsBlueprint::sType = typeInfo;
    if (!gSRuleFootprintsBlueprintTypeInfoPreregistered) {
      scfa::PreRegisterRType(typeid(SRuleFootprintsBlueprint), typeInfo);
      gSRuleFootprintsBlueprintTypeInfoPreregistered = true;
    }

    return typeInfo;
  }

  /**
   * Preregisters `SRuleFootprintsBlueprint` RTTI.
   */
  void register_SRuleFootprintsBlueprintTypeInfoStartup()
  {
    (void)preregister_SRuleFootprintsBlueprintTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SRuleFootprintsBlueprintTypeInfoStartup_6adcb7,
  moho::register_SRuleFootprintsBlueprintTypeInfoStartup
)

SCFA_PREREGISTER_INIT(
  preregister_SRuleFootprintsBlueprintTypeInfo_6adcb7,
  moho::preregister_SRuleFootprintsBlueprintTypeInfo
)
