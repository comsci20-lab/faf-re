// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/command/SSTITarget.h"

#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Global.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  class EntIdTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override
    {
      return "EntId";
    }

    void Init() override
    {
      size_ = sizeof(std::int32_t);
      scfa::RType::Init();
      Finish();
    }
  };

  class SSTITargetTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override
    {
      return "SSTITarget";
    }

    void Init() override
    {
      size_ = sizeof(moho::SSTITarget);
      scfa::RType::Init();
      Finish();
    }
  };

  // Forward declarations: SSTITargetSerializer's constructor below binds
  // these as its load/save callback pointers; their bodies are defined
  // further down in this same anonymous namespace.

  [[nodiscard]] scfa::RType* ResolveTargetType()
  {
    static scfa::RType* sType = nullptr;
    if (sType == nullptr) {
      sType = scfa::REF_FindFirstTypeNamed(
        {"ESTITargetType", "Moho::ESTITargetType", "EAiTargetType", "Moho::EAiTargetType"}
      );
      if (sType == nullptr) {
        sType = scfa::LookupRType(typeid(moho::EAiTargetType));
      }
    }
    return sType;
  }

  [[nodiscard]] scfa::RType* ResolveEntIdType()
  {
    static scfa::RType* sType = nullptr;
    if (sType == nullptr) {
      sType = scfa::RTypeOf<moho::EntIdValue>();
    }
    return sType;
  }

} // namespace

namespace moho
{
  /**
   * Constructs/preregisters RTTI metadata for `EntId`.
   */
  scfa::RType* preregister_EntIdTypeInfo()
  {
    static EntIdTypeInfo typeInfo;
    // Keying this on `typeid(std::int32_t)` instead made it race `intTypeInfo`
    // (RIntegerTypes.cpp) for the one `typeid(int)` slot in the first-wins
    // preregistration map, and win it: every reflected `int` field in the
    // engine then resolved to this descriptor, which has no `SetLexical`, so
    // `SCR_LuaBuildObject` rejected every integer blueprint value with "Invalid
    // value for EntId at 0x…" and left the field at its default.
    scfa::PreRegisterRType(typeid(EntIdValue), &typeInfo);
    return &typeInfo;
  }

  /**
   * Constructs/preregisters RTTI metadata for `SSTITarget`.
   */
  scfa::RType* preregister_SSTITargetTypeInfo()
  {
    static SSTITargetTypeInfo typeInfo;
    scfa::PreRegisterRType(typeid(SSTITarget), &typeInfo);
    return &typeInfo;
  }

  /**
   * Reads target-kind enum, then conditionally deserializes either entity-id
   * payload or ground-position payload.
   */
  void SSTITarget::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (archive == nullptr) {
      return;
    }

    const scfa::RRef nullOwner{};

    scfa::RType* const targetType = ResolveTargetType();
    SCFA_ASSERT(targetType != nullptr);
    archive->Read(targetType, &mType, nullOwner);

    if (mType == EAiTargetType::AITARGET_Entity) {
      scfa::RType* const entIdType = ResolveEntIdType();
      SCFA_ASSERT(entIdType != nullptr);
      archive->Read(entIdType, &mEntityId, nullOwner);
      return;
    }

    if (mType == EAiTargetType::AITARGET_Ground) {
      scfa::RType* const vec3Type = scfa::RTypeOf<moho::math::Vector3f>();
      SCFA_ASSERT(vec3Type != nullptr);
      archive->Read(vec3Type, &mPos, nullOwner);
    }
  }

  /**
   * Writes target-kind enum, then conditionally serializes either entity-id
   * payload or ground-position payload.
   */
  void SSTITarget::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (archive == nullptr) {
      return;
    }

    const scfa::RRef nullOwner{};

    scfa::RType* const targetType = ResolveTargetType();
    SCFA_ASSERT(targetType != nullptr);
    archive->Write(targetType, &mType, nullOwner);

    if (mType == EAiTargetType::AITARGET_Entity) {
      scfa::RType* const entIdType = ResolveEntIdType();
      SCFA_ASSERT(entIdType != nullptr);
      archive->Write(entIdType, &mEntityId, nullOwner);
      return;
    }

    if (mType == EAiTargetType::AITARGET_Ground) {
      scfa::RType* const vec3Type = scfa::RTypeOf<moho::math::Vector3f>();
      SCFA_ASSERT(vec3Type != nullptr);
      archive->Write(vec3Type, &mPos, nullOwner);
    }
  }
} // namespace moho

namespace
{
  struct SSTITargetTypeInfoBootstrap
  {
    SSTITargetTypeInfoBootstrap()
    {
      (void)moho::preregister_EntIdTypeInfo();
      (void)moho::preregister_SSTITargetTypeInfo();
    }
  };

  [[maybe_unused]] SSTITargetTypeInfoBootstrap gSSTITargetTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_EntIdTypeInfo_dd3051,
  moho::preregister_EntIdTypeInfo
)
SCFA_PREREGISTER_INIT(
  preregister_SSTITargetTypeInfo_dd3051,
  moho::preregister_SSTITargetTypeInfo
)

namespace moho
{
  struct SSTITargetSerializer : scfa::SerSaveLoadHelper<SSTITarget>
  {};
} // namespace moho

namespace
{
  moho::SSTITargetSerializer gSSTITargetSerializer;
} // namespace
