// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SMinMaxTypeInfo.h"

#include <typeinfo>

#include "moho/sim/SMinMax.h"

namespace
{
  moho::SMinMaxFloatTypeInfo gSMinMaxFloatTypeInfo;
  moho::SMinMaxUint32TypeInfo gSMinMaxUint32TypeInfo;

  /**
   * Appends `"Min"` / `"Max"` float lanes to one `SMinMax<float>` type.
   */
  scfa::RField* AddSMinMaxFloatFields(
    scfa::RType* const type
  )
  {
    type->AddField<float>("Min", 0);
    return type->AddField<float>("Max", 4);
  }

  template <typename TObject>
  void MaterializeReflectionSingleton(
    TObject& singleton
  )
  {
    (void)singleton;
  }

  /**
   * Materializes the global reflection descriptor for `SMinMax<float>`.
   */
  void RegisterSMinMaxFloatTypeInfoBootstrap()
  {
    MaterializeReflectionSingleton(gSMinMaxFloatTypeInfo);
  }

  /**
   * Materializes the global reflection descriptor for `SMinMax<uint32_t>`.
   */
  void RegisterSMinMaxUint32TypeInfoBootstrap()
  {
    MaterializeReflectionSingleton(gSMinMaxUint32TypeInfo);
  }

  struct SMinMaxTypeInfoBootstrap
  {
    SMinMaxTypeInfoBootstrap()
    {
      RegisterSMinMaxFloatTypeInfoBootstrap();
      RegisterSMinMaxUint32TypeInfoBootstrap();
    }
  };

  SMinMaxTypeInfoBootstrap gSMinMaxTypeInfoBootstrap;
} // namespace

namespace moho
{
  SMinMaxFloatTypeInfo::SMinMaxFloatTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SMinMax<float>), this);
  }

  SMinMaxFloatTypeInfo::~SMinMaxFloatTypeInfo() = default;

  const char* SMinMaxFloatTypeInfo::GetName() const
  {
    return "SMinMax<float>";
  }

  void SMinMaxFloatTypeInfo::Init()
  {
    size_ = sizeof(SMinMax<float>);
    scfa::RType::Init();
    AddSMinMaxFloatFields(this);
    Finish();
  }

  SMinMaxUint32TypeInfo::SMinMaxUint32TypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SMinMax<std::uint32_t>), this);
  }

  SMinMaxUint32TypeInfo::~SMinMaxUint32TypeInfo() = default;

  const char* SMinMaxUint32TypeInfo::GetName() const
  {
    return "SMinMax<uint32>";
  }

  void SMinMaxUint32TypeInfo::Init()
  {
    size_ = sizeof(SMinMax<std::uint32_t>);
    scfa::RType::Init();
    AddField<unsigned int>("Min", 0);
    AddField<unsigned int>("Max", 4);
    Finish();
  }
} // namespace moho
