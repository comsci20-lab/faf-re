// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/STIMapReflection.h"

#include <typeinfo>

#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/SerializationError.h"
#include "moho/sim/STIMap.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  class STIMapTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override
    {
      return "STIMap";
    }

    void Init() override
    {
      size_ = sizeof(moho::STIMap);
      scfa::RType::Init();
      Finish();
    }
  };

  [[nodiscard]] scfa::RType* CachedSTIMapTypeVariant1()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::LookupRType(typeid(moho::STIMap));
      if (!cached) {
        cached = moho::preregister_STIMapTypeInfo();
      }
    }
    return cached;
  }

  [[nodiscard]] scfa::RType* CachedSTIMapTypeVariant2()
  {
    return CachedSTIMapTypeVariant1();
  }

} // namespace

namespace moho
{
  /**
   * Constructs/preregisters RTTI metadata for `STIMap`.
   */
  scfa::RType* preregister_STIMapTypeInfo()
  {
    static STIMapTypeInfo typeInfo;
    scfa::PreRegisterRType(typeid(STIMap), &typeInfo);
    return &typeInfo;
  }
} // namespace moho

namespace scfa
{
  scfa::RRef* RRef_STIMap(
    scfa::RRef* const outRef,
    moho::STIMap* const value
  )
  {
    if (!outRef) {
      return nullptr;
    }

    outRef->mObj = value;
    outRef->mType = CachedSTIMapTypeVariant2();
    return outRef;
  }

  moho::STIMap* ReadPointerSTIMap(
    scfa::ReadArchive* const archive,
    const scfa::RRef& ownerRef
  )
  {
    if (!archive) {
      return nullptr;
    }

    const scfa::TrackedPointerInfo& tracked = scfa::ReadRawPointer(archive, ownerRef);
    if (!tracked.object) {
      return nullptr;
    }

    scfa::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;
    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, CachedSTIMapTypeVariant1());
    if (upcast.mObj) {
      return static_cast<moho::STIMap*>(upcast.mObj);
    }

    const scfa::RType* const expectedType = CachedSTIMapTypeVariant1();
    const char* const expectedName = expectedType ? expectedType->GetName() : "STIMap";
    const char* const actualName = source.GetTypeName();

    const fa::string message = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expectedName ? expectedName : "STIMap",
      actualName ? actualName : "null"
    );
    throw scfa::SerializationError(message.c_str());
  }

  scfa::WriteArchive* WriteUnownedPointerSTIMap(
    moho::STIMap* const value,
    scfa::WriteArchive* const archive,
    const scfa::RRef& ownerRef
  )
  {
    if (!archive) {
      return nullptr;
    }

    scfa::RRef pointerRef{};
    (void)scfa::RRef_STIMap(&pointerRef, value);
    scfa::WriteRawPointer(archive, pointerRef, scfa::TrackedPointerState::Unowned, ownerRef);
    return archive;
  }
} // namespace scfa

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_STIMapTypeInfo_f195ea,
  moho::preregister_STIMapTypeInfo
)
