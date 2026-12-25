// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/EResourceTypeTypeInfo.h"

#include <utility>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::EResourceTypeTypeInfo& AcquireEResourceTypeTypeInfo()
  {
    static moho::EResourceTypeTypeInfo sInstance;
    return sInstance;
  }

  /**
   * Default-constructs the `scfa::SerHelperBase` base (which self-links this
   * helper onto the process-global pending-helper list) and binds the load/save
   * callback fields; `Init()` is dispatched later, from
   * `scfa::SerHelperBase::InitNewHelpers`.
   *
   * Previously modeled in this file as a hand-rolled
   * `{ void* mVtable; SerHelperBase* mHelperNext, mHelperPrev; ... }` POD.
   * Worse than the sibling conversions in this same pass: its only wiring
   * function, `InitializeEResourceTypePrimitiveSerializerStartupThunk` (not the
   * real one), was `[[maybe_unused]]` and genuinely never called from anywhere
   * -- not even from an eager bootstrap struct like the others had -- so
   * `EResourceType`'s serialize/deserialize callbacks were never installed
   * under any code path at all. `SerHelperBase`'s own ctor now performs the
   * real self-registration onto the pending-helper list.
   *
   * See `scfa::PrimitiveSerHelper<T,IntType>`'s per-instantiation address list
   * in `Reflection.h`.
   */
  scfa::PrimitiveSerHelper<moho::EResourceType, int> gEResourceTypePrimitiveSerializer;
} // namespace

namespace moho
{
  /**
   * Preregisters this type descriptor under `typeid(EResourceType)` so `scfa::LookupRType` can resolve it later. The
   * base `REnumType`/`RType` subobject and vtable install are handled by the compiler-generated base ctor chain.
   */
  EResourceTypeTypeInfo::EResourceTypeTypeInfo()
  {
    scfa::PreRegisterRType(typeid(EResourceType), this);
  }

  /**
   * The vtable-slot-0 deleting-destructor thunk (`this, deleteFlags` shape: runs this destructor then conditionally
   * frees the object) is the compiler-generated override the `override` destructor below already emits.
   */
  EResourceTypeTypeInfo::~EResourceTypeTypeInfo() = default;

  const char* EResourceTypeTypeInfo::GetName() const
  {
    return "EResourceType";
  }

  void EResourceTypeTypeInfo::Init()
  {
    size_ = sizeof(EResourceType);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EResourceTypeTypeInfo::AddEnums()
  {
    mPrefix = "RESTYPE_";

    AddEnum(StripPrefix("RESTYPE_None"), std::to_underlying(RESTYPE_None));
    AddEnum(StripPrefix("RESTYPE_Mass"), std::to_underlying(RESTYPE_Mass));
    AddEnum(StripPrefix("RESTYPE_Hydrocarbon"), std::to_underlying(RESTYPE_Hydrocarbon));
    AddEnum(StripPrefix("RESTYPE_Max"), std::to_underlying(RESTYPE_Max));
  }

  /**
   * Constructs the global `EResourceTypeTypeInfo` descriptor (preregistering
   * it under `typeid(EResourceType)` as a side effect of its constructor).
   */
  void register_EResourceTypeTypeInfo()
  {
    (void)AcquireEResourceTypeTypeInfo();
  }
} // namespace moho

namespace
{
  struct EResourceTypeTypeInfoBootstrap
  {
    EResourceTypeTypeInfoBootstrap()
    {
      moho::register_EResourceTypeTypeInfo();
    }
  };

  [[maybe_unused]] EResourceTypeTypeInfoBootstrap gEResourceTypeTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run this descriptor registration ahead of every
// consumer that calls scfa::LookupRType(typeid(EResourceType)). See
// StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EResourceTypeTypeInfo_bc95f0,
  moho::register_EResourceTypeTypeInfo
)
