// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "legacy/containers/Vector.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/ai/CAiSiloBuildImplTypeInfo.h"

#include <cstdlib>
#include <cstdint>
#include <list>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/RListType.h"
#include "moho/ai/CAiSiloBuildImpl.h"
#include "moho/ai/CAiSiloBuildImplSerializer.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  class SSiloBuildInfoTypeInfo final : public scfa::RType
  {
  public:
    ~SSiloBuildInfoTypeInfo() override;
    [[nodiscard]] const char* GetName() const override;
    void Init() override;
  };

  [[nodiscard]] SSiloBuildInfoTypeInfo* AcquireSSiloBuildInfoTypeInfo()
  {
    static SSiloBuildInfoTypeInfo sInstance;
    return &sInstance;
  }

  [[nodiscard]] CAiSiloBuildImplTypeInfo* AcquireCAiSiloBuildImplTypeInfo()
  {
    static CAiSiloBuildImplTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Constructs and preregisters static `SSiloBuildInfoTypeInfo` storage.
   */
  [[nodiscard]] scfa::RType* preregister_SSiloBuildInfoTypeInfo()
  {
    SSiloBuildInfoTypeInfo* const typeInfo = AcquireSSiloBuildInfoTypeInfo();
    scfa::PreRegisterRType(typeid(SSiloBuildInfo), typeInfo);
    return typeInfo;
  }

  /**
   * Constructs and preregisters static `CAiSiloBuildImplTypeInfo` storage.
   */
  [[nodiscard]] scfa::RType* preregister_CAiSiloBuildImplTypeInfo()
  {
    CAiSiloBuildImplTypeInfo* const typeInfo = AcquireCAiSiloBuildImplTypeInfo();
    scfa::PreRegisterRType(typeid(CAiSiloBuildImpl), typeInfo);
    return typeInfo;
  }

  /**
   * Constructs the `scfa::RListType<ESiloType>` static, which preregisters it
   * for `typeid(fa::list<ESiloType>)`, and returns it.
   */
  [[nodiscard]] scfa::RType* preregister_ESiloTypeListTypeInfo()
  {
    static scfa::RListType<ESiloType> sInstance;
    return &sInstance;
  }

} // namespace

SSiloBuildInfoTypeInfo::~SSiloBuildInfoTypeInfo() = default;

const char* SSiloBuildInfoTypeInfo::GetName() const
{
  return "SSiloBuildInfo";
}

void SSiloBuildInfoTypeInfo::Init()
{
  size_ = sizeof(SSiloBuildInfo);
  scfa::RType::Init();
  Finish();
}

CAiSiloBuildImplTypeInfo::~CAiSiloBuildImplTypeInfo() = default;

const char* CAiSiloBuildImplTypeInfo::GetName() const
{
  return "CAiSiloBuildImpl";
}

/**
 * Registers `IAiSiloBuild` as this type's reflected base at offset 0.
 */
void CAiSiloBuildImplTypeInfo::AddBase_IAiSiloBuild(
  scfa::RType* const typeInfo
)
{
  scfa::AddBaseIfPresent(typeInfo, scfa::RTypeOf<IAiSiloBuild>(), 0);
}

void CAiSiloBuildImplTypeInfo::Init()
{
  size_ = sizeof(CAiSiloBuildImpl);
  scfa::RType::Init();

  AddBase_IAiSiloBuild(this);
  Finish();
}

/**
 * Registers `SSiloBuildInfo` RTTI type-info.
 */
void moho::register_SSiloBuildInfoTypeInfo()
{
  (void)preregister_SSiloBuildInfoTypeInfo();
}

/**
 * Registers `CAiSiloBuildImpl` RTTI type-info.
 */
void moho::register_CAiSiloBuildImplTypeInfo()
{
  (void)preregister_CAiSiloBuildImplTypeInfo();
}

/**
 * Registers reflected `fa::list<ESiloType>` type-info.
 */
void moho::register_ESiloTypeListTypeInfo()
{
  (void)preregister_ESiloTypeListTypeInfo();
}

namespace
{
  struct CAiSiloBuildTypeInfoBootstrap
  {
    CAiSiloBuildTypeInfoBootstrap()
    {
      moho::register_SSiloBuildInfoTypeInfo();
      (void)moho::register_SSiloBuildInfoSerializer();
      moho::register_CAiSiloBuildImplTypeInfo();
      (void)moho::register_CAiSiloBuildImplSerializer();
      moho::register_ESiloTypeListTypeInfo();
    }
  };

  [[maybe_unused]] CAiSiloBuildTypeInfoBootstrap gCAiSiloBuildTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SSiloBuildInfoTypeInfo_cefa38,
  moho::register_SSiloBuildInfoTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_CAiSiloBuildImplTypeInfo_cefa38,
  moho::register_CAiSiloBuildImplTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_ESiloTypeListTypeInfo_cefa38,
  moho::register_ESiloTypeListTypeInfo
)

SCFA_PREREGISTER_INIT(
  AcquireSSiloBuildInfoTypeInfo_cefa38,
  AcquireSSiloBuildInfoTypeInfo
)
SCFA_PREREGISTER_INIT(
  AcquireCAiSiloBuildImplTypeInfo_cefa38,
  AcquireCAiSiloBuildImplTypeInfo
)
