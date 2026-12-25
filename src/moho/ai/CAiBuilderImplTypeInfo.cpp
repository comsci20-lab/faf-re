// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/CAiBuilderImplTypeInfo.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/SerializationError.h"
#include "moho/ai/CAiBuilderImpl.h"
#include "moho/misc/Stats.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  using BuilderRebuildMapStorage = std::map<unsigned int, const RUnitBlueprint*>;

  class CAiBuilderRebuildMapTypeInfo final : public scfa::RType
  {
  public:
    ~CAiBuilderRebuildMapTypeInfo() override = default;

    [[nodiscard]] const char* GetName() const override;
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;
    void Init() override;
  };

  [[nodiscard]] CAiBuilderImplTypeInfo* AcquireCAiBuilderImplTypeInfo()
  {
    static CAiBuilderImplTypeInfo sInstance;
    return &sInstance;
  }

  [[nodiscard]] CAiBuilderRebuildMapTypeInfo* AcquireCAiBuilderRebuildMapTypeInfo()
  {
    static CAiBuilderRebuildMapTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Registers `IAiBuilder` as one reflected base lane for `CAiBuilderImpl`.
   */
  void AddIAiBuilderBaseToCAiBuilderImplType(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBase<IAiBuilder>(typeInfo);
  }

  [[nodiscard]] scfa::RRef MakeBlueprintObjectRef(
    const RUnitBlueprint* const blueprint
  )
  {
    scfa::RRef out{};
    out.mObj = nullptr;
    out.mType = scfa::RTypeOf<RUnitBlueprint>();
    if (!blueprint) {
      return out;
    }

    auto* const mutableBlueprint = const_cast<RUnitBlueprint*>(blueprint);
    scfa::RType* dynamicType = out.mType;
    try {
      dynamicType = scfa::LookupRType(typeid(*mutableBlueprint));
    } catch (...) {
      dynamicType = out.mType;
    }

    std::int32_t baseOffset = 0;
    const bool derived =
      dynamicType != nullptr && out.mType != nullptr && dynamicType->IsDerivedFrom(out.mType, &baseOffset);
    out.mObj = derived ? scfa::CompleteObject(mutableBlueprint, baseOffset) : static_cast<void*>(mutableBlueprint);
    out.mType = dynamicType ? dynamicType : out.mType;
    return out;
  }

  [[nodiscard]] const RUnitBlueprint* DecodeTrackedBlueprintPointer(
    const scfa::TrackedPointerInfo& tracked
  )
  {
    if (!tracked.object) {
      return nullptr;
    }

    scfa::RType* const expectedType = scfa::RTypeOf<RUnitBlueprint>();
    if (!expectedType || !tracked.type) {
      return static_cast<const RUnitBlueprint*>(tracked.object);
    }

    scfa::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;

    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, expectedType);
    if (upcast.mObj) {
      return static_cast<const RUnitBlueprint*>(upcast.mObj);
    }

    const char* const expected = expectedType->GetName();
    const char* const actual = source.GetTypeName();
    const fa::string message = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expected ? expected : "RUnitBlueprint",
      actual ? actual : "null"
    );
    throw scfa::SerializationError(message.c_str());
  }

  /**
   * Deserializes one rebuild-map lane by clearing existing entries, then
   * reading `(key, blueprint pointer)` pairs into tree storage.
   */
  void DeserializeBuilderRebuildMap(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    auto* const map = static_cast<SBuilderRebuildMap*>(objectPtr);

    unsigned int count = 0u;
    archive->ReadCount(&count);
    map->clear();

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      unsigned int key = 0u;
      archive->ReadUInt(&key);
      const scfa::TrackedPointerInfo tracked = scfa::ReadRawPointer(archive, owner);
      (void)map->insert({key, DecodeTrackedBlueprintPointer(tracked)});
    }
  }

  /**
   * Serializes one rebuild-map lane as map size followed by
   * `(key, blueprint pointer)` pairs in key order.
   */
  void SerializeBuilderRebuildMap(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    const auto* const map = static_cast<const SBuilderRebuildMap*>(objectPtr);
    const unsigned int count = map ? static_cast<unsigned int>(map->size()) : 0u;
    archive->WriteUInt(count);

    if (!map || map->empty()) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (const auto& [key, blueprint] : *map) {
      archive->WriteUInt(key);
      scfa::WriteRawPointer(archive, MakeBlueprintObjectRef(blueprint), scfa::TrackedPointerState::Unowned, owner);
    }
  }

} // namespace

/**
 * Preregisters `CAiBuilderImpl` RTTI so lookup resolves to this type helper.
 */
CAiBuilderImplTypeInfo::CAiBuilderImplTypeInfo()
{
  scfa::PreRegisterRType(typeid(CAiBuilderImpl), this);
}

CAiBuilderImplTypeInfo::~CAiBuilderImplTypeInfo() = default;

const char* CAiBuilderImplTypeInfo::GetName() const
{
  return "CAiBuilderImpl";
}

void CAiBuilderImplTypeInfo::Init()
{
  size_ = sizeof(CAiBuilderImpl);
  scfa::RType::Init();
  AddIAiBuilderBaseToCAiBuilderImplType(this);
  Finish();
}

/**
 * Builds `map<unsigned int,RUnitBlueprint const *>` once from the key and value descriptors' own names and returns it.
 * The value descriptor comes from `RUnitBlueprint::GetPointerType()`, evaluated before the key lookup.
 */
const char* CAiBuilderRebuildMapTypeInfo::GetName() const
{
  static const fa::string sName = scfa::STR_Printf(
    "map<%s,%s>", scfa::RTypeOf<unsigned int>()->GetName(), RUnitBlueprint::GetPointerType()->GetName()
  );
  return sName.c_str();
}

fa::string CAiBuilderRebuildMapTypeInfo::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string lexical = scfa::RType::GetLexical(ref);
  const auto* const map = static_cast<const SBuilderRebuildMap*>(ref.mObj);
  const unsigned int count = map ? static_cast<unsigned int>(map->size()) : 0u;
  return scfa::STR_Printf("%s, size=%d", lexical.c_str(), static_cast<int>(count));
}

void CAiBuilderRebuildMapTypeInfo::Init()
{
  size_ = sizeof(SBuilderRebuildMap);
  version_ = 1;
  serLoadFunc_ = &DeserializeBuilderRebuildMap;
  serSaveFunc_ = &SerializeBuilderRebuildMap;
}

/**
 * Constructs startup-owned `CAiBuilderImplTypeInfo` storage and installs
 * process-exit cleanup.
 */
void moho::register_CAiBuilderImplTypeInfo()
{
  (void)AcquireCAiBuilderImplTypeInfo();
}

/**
 * Constructs/preregisters reflection metadata for
 * `std::map<unsigned int,moho::RUnitBlueprint const *>`.
 */
scfa::RType* moho::preregister_CAiBuilderRebuildMapTypeInfo()
{
  scfa::RType* const type = AcquireCAiBuilderRebuildMapTypeInfo();
  scfa::PreRegisterRType(typeid(BuilderRebuildMapStorage), type);
  return type;
}

/**
 * Preregisters builder rebuild-map RTTI and installs process-exit cleanup.
 */
void moho::register_CAiBuilderRebuildMapTypeInfo()
{
  (void)preregister_CAiBuilderRebuildMapTypeInfo();
}

namespace
{
  struct CAiBuilderImplTypeInfoBootstrap
  {
    CAiBuilderImplTypeInfoBootstrap()
    {
      moho::register_CAiBuilderImplTypeInfo();
      (void)moho::register_CAiBuilderRebuildMapTypeInfo();
    }
  };

  [[maybe_unused]] CAiBuilderImplTypeInfoBootstrap gCAiBuilderImplTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CAiBuilderImplTypeInfo_a07870,
  moho::register_CAiBuilderImplTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_CAiBuilderRebuildMapTypeInfo_a07870,
  moho::register_CAiBuilderRebuildMapTypeInfo
)

SCFA_PREREGISTER_INIT(
  preregister_CAiBuilderRebuildMapTypeInfo_a07870,
  moho::preregister_CAiBuilderRebuildMapTypeInfo
)
