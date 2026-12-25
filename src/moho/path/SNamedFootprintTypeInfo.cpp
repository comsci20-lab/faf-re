// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/path/SNamedFootprintTypeInfo.h"

#include <cstddef>
#include <typeinfo>

#include "scfa/core/reflection/RListType.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "moho/path/SNamedFootprint.h"

namespace moho
{
  SNamedFootprintTypeInfo::SNamedFootprintTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SNamedFootprint), this);
  }

  /**
   * Releases the reflected field and base vector storage.
   */
  SNamedFootprintTypeInfo::~SNamedFootprintTypeInfo() = default;

  /**
   * Returns the reflected type label for `SNamedFootprint`.
   */
  const char* SNamedFootprintTypeInfo::GetName() const
  {
    return "SNamedFootprint";
  }

  /**
   * Sets the reflected size, installs the base and fields, and finalizes the
   * type.
   */
  void SNamedFootprintTypeInfo::Init()
  {
    size_ = sizeof(SNamedFootprint);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  /**
   * Registers `SFootprint` as this type's reflected base at offset 0, looking
   * its type up once into `SFootprint::sType`.
   */
  void SNamedFootprintTypeInfo::AddBase_SFootprint(
    scfa::RType* const typeInfo
  )
  {
    if (SFootprint::sType == nullptr) {
      SFootprint::sType = scfa::LookupRType(typeid(SFootprint));
    }

    scfa::RType* const baseType = SFootprint::sType;
    typeInfo->AddBase(scfa::RField{baseType->GetName(), baseType, 0, 0, nullptr});
  }

  /**
   * The `SFootprint` base, then `Name` and `Index`.
   */
  void SNamedFootprintTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    AddBase_SFootprint(typeInfo);
    typeInfo->AddField<fa::string>("Name", offsetof(SNamedFootprint, mName));
    typeInfo->AddField<int>("Index", offsetof(SNamedFootprint, mIndex));
  }

  /**
   * Constructs the `SNamedFootprintTypeInfo` static, which preregisters it, and
   * returns it.
   */
  scfa::RType* preregister_SNamedFootprintTypeInfo()
  {
    static SNamedFootprintTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Preregisters `SNamedFootprint` RTTI.
   */
  void register_SNamedFootprintTypeInfoStartup()
  {
    (void)preregister_SNamedFootprintTypeInfo();
  }

  /**
   * Constructs the `scfa::RListType<SNamedFootprint>` static, which preregisters
   * it for `typeid(fa::list<SNamedFootprint>)`, and returns it.
   */
  scfa::RType* preregister_SNamedFootprintListTypeInfo()
  {
    static scfa::RListType<SNamedFootprint> sInstance;
    return &sInstance;
  }

  /**
   * Preregisters `fa::list<SNamedFootprint>` RTTI.
   */
  void register_SNamedFootprintListTypeInfoStartup()
  {
    (void)preregister_SNamedFootprintListTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SNamedFootprintTypeInfoStartup_dd003b,
  moho::register_SNamedFootprintTypeInfoStartup
)
SCFA_PREREGISTER_INIT(
  register_SNamedFootprintListTypeInfoStartup_dd003b,
  moho::register_SNamedFootprintListTypeInfoStartup
)
