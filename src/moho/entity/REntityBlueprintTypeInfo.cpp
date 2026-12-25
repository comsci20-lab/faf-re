// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/REntityBlueprintTypeInfo.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <stdexcept>
#include <typeinfo>
#include <type_traits>
#include <utility>

#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"
#include "moho/collision/ECollisionShape.h"
#include "moho/entity/REntityBlueprint.h"
#include "moho/resource/RResId.h"
#include "moho/resource/blueprints/RBlueprint.h"
#include "moho/sim/SFootprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::REntityBlueprintTypeInfo;

  [[nodiscard]] TypeInfo& AcquireREntityBlueprintTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  void AddEnumEntry(
    scfa::REnumType* const typeInfo,
    const char* const token,
    const int value
  )
  {
    typeInfo->AddEnum(typeInfo->StripPrefix(token), value);
  }

  class EFootprintFlagsTypeInfo final : public scfa::REnumType
  {
  public:
    [[nodiscard]] const char* GetName() const override
    {
      return "EFootprintFlags";
    }

    /**
     * `EFootprintFlagsTypeInfo` adds no data members of its own, so the vtable-slot-2 scalar deleting destructor just
     * tail-calls `scfa::REnumType::~REnumType` then conditionally frees the object.
     */
    ~EFootprintFlagsTypeInfo() override = default;

    /**
     * Sets enum size metadata, initializes enum RTTI base lanes, then registers
     * footprint-flag entries and finalizes the type.
     */
    void Init() override
    {
      size_ = sizeof(moho::EFootprintFlags);
      scfa::RType::Init();
      AddEnums();
      Finish();
    }

  private:
    /**
     * Registers reflected footprint-flag enum names under the `FPFLAGS_`
     * prefix.
     */
    void AddEnums()
    {
      mPrefix = "FPFLAGS_";
      AddEnumEntry(this, "FPFLAG_None", 0);
      AddEnumEntry(this, "FPFLAG_IgnoreStructures", 1);
    }
  };

  class RStringVectorTypeInfo final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RStringVectorTypeInfo() override;

    /**
     * Lazily builds/caches the reflected lexical type label for one `vector<string>` lane using the current reflected
     * string element type name.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Appends `size=` metadata to inherited lexical text for one reflected
     * `vector<string>` value.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    /**
     * Sets reflected vector size/version and installs archive serializer lanes
     * for one `vector<string>` descriptor.
     */
    void Init() override;

    /**
     * Reads one serialized string-vector lane (count + string elements) and
     * replaces destination storage.
     */
    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Writes one reflected string-vector lane as count + element payloads.
     */
    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    [[nodiscard]] scfa::RRef SubscriptIndex(void* obj, int ind) const override;
    [[nodiscard]] size_t GetCount(void* obj) const override;
    /**
     * Resizes one reflected string-vector lane to a requested count using a
     * default-constructed fill string.
     */
    void SetCount(void* obj, int count) const override;
  };

  using StringVector = fa::vector<fa::string>;
  constexpr std::size_t kStringVectorMaxElements = 0x9249249u;

  RStringVectorTypeInfo::~RStringVectorTypeInfo() = default;

  /**
   * Builds `vector<std::string>` once from the reflected string element type
   * name and returns it.
   */
  const char* RStringVectorTypeInfo::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("vector<%s>", scfa::RTypeOf<fa::string>()->GetName());
    return sName.c_str();
  }

  fa::string RStringVectorTypeInfo::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  const scfa::RIndexed* RStringVectorTypeInfo::IsIndexed() const
  {
    return this;
  }

  void RStringVectorTypeInfo::Init()
  {
    size_ = sizeof(fa::vector<fa::string>);
    version_ = 1;
    serLoadFunc_ = &RStringVectorTypeInfo::SerLoad;
    serSaveFunc_ = &RStringVectorTypeInfo::SerSave;
  }

  /**
   * Ensures a reflected string vector has enough capacity for a pending load or
   * append sequence and preserves any pre-existing elements.
   */
  [[nodiscard]] std::size_t EnsureStringVectorCapacity(
    StringVector& value,
    const std::size_t requestedCount
  )
  {
    if (requestedCount > kStringVectorMaxElements) {
      throw std::length_error("vector<T> overlong");
    }

    const std::size_t currentCount = value.size();
    if (currentCount < requestedCount) {
      value.reserve(requestedCount);
    }

    return currentCount;
  }

  /**
   * Reads one serialized string-vector lane (count + string elements) and
   * replaces destination storage.
   */
  void RStringVectorTypeInfo::SerLoad(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const
  )
  {
    if (archive == nullptr || objectPtr == 0) {
      return;
    }

    auto* const storage = static_cast<StringVector*>(objectPtr);
    unsigned int count = 0u;
    archive->ReadCount(&count);

    StringVector loaded{};
    (void)EnsureStringVectorCapacity(loaded, static_cast<std::size_t>(count));

    for (unsigned int index = 0; index < count; ++index) {
      fa::string value{};
      archive->ReadString(&value);
      loaded.push_back(value);
    }

    *storage = loaded;
  }

  void RStringVectorTypeInfo::SerSave(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const
  )
  {
    if (archive == nullptr) {
      return;
    }

    auto* const storage = static_cast<StringVector*>(objectPtr);
    const unsigned int count = storage != nullptr ? static_cast<unsigned int>(storage->size()) : 0u;
    archive->WriteUInt(count);

    if (storage == nullptr) {
      return;
    }

    for (fa::string& value : *storage) {
      archive->WriteString(&value);
    }
  }

  scfa::RRef RStringVectorTypeInfo::SubscriptIndex(
    void* const obj,
    const int ind
  ) const
  {
    scfa::RRef out{};
    out.mType = scfa::RTypeOf<fa::string>();

    auto* const storage = static_cast<StringVector*>(obj);
    if (!storage || ind < 0 || static_cast<std::size_t>(ind) >= storage->size()) {
      return out;
    }

    out.mObj = &(*storage)[static_cast<std::size_t>(ind)];
    return out;
  }

  size_t RStringVectorTypeInfo::GetCount(
    void* const obj
  ) const
  {
    const auto* const storage = static_cast<const StringVector*>(obj);
    return storage ? storage->size() : 0u;
  }

  /**
   * Resizes one reflected string-vector lane to a requested count using a
   * default-constructed fill string.
   */
  void RStringVectorTypeInfo::SetCount(
    void* const obj,
    const int count
  ) const
  {
    auto* const storage = static_cast<StringVector*>(obj);
    if (!storage || count < 0) {
      return;
    }

    fa::string fill{};
    storage->resize(static_cast<std::size_t>(count), fill);
  }

  /**
   * Materializes the `EFootprintFlags` enum type descriptor and preregisters
   * it against `typeid(moho::EFootprintFlags)`.
   */
  [[nodiscard]] EFootprintFlagsTypeInfo* AcquireEFootprintFlagsTypeInfo()
  {
    static EFootprintFlagsTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(moho::EFootprintFlags), &sInstance);
    return &sInstance;
  }

  /**
   * Materializes the reflected `vector<string>` descriptor and preregisters
   * it against `typeid(fa::vector<fa::string>)`.
   */
  [[nodiscard]] RStringVectorTypeInfo* AcquireRStringVectorTypeInfo()
  {
    static RStringVectorTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(fa::vector<fa::string>), &sInstance);
    return &sInstance;
  }

  struct TypeInfoRTypePair
  {
    const std::type_info* typeInfo;
    scfa::RType* rType;
  };

  struct TypeInfoCache3
  {
    bool initialized;
    TypeInfoRTypePair entries[3];
  };

  template <typename TObject>
  [[nodiscard]] scfa::RRef* BuildTypedRefWithCache(
    scfa::RRef* const outRef,
    TObject* const value,
    const std::type_info& declaredType,
    scfa::RType*& declaredTypeCache,
    TypeInfoCache3& cache
  )
  {
    if (outRef == nullptr) {
      return nullptr;
    }

    scfa::RType* declaredRuntimeType = declaredTypeCache;
    if (declaredRuntimeType == nullptr) {
      declaredRuntimeType = scfa::LookupRType(declaredType);
      declaredTypeCache = declaredRuntimeType;
    }

    const std::type_info* runtimeTypeInfo = &declaredType;
    if constexpr (std::is_polymorphic_v<TObject>) {
      if (value != nullptr) {
        runtimeTypeInfo = &typeid(*value);
      }
    }

    if (value == nullptr || (*runtimeTypeInfo == declaredType)) {
      outRef->mObj = value;
      outRef->mType = declaredRuntimeType;
      return outRef;
    }

    if (!cache.initialized) {
      cache.initialized = true;
      for (TypeInfoRTypePair& entry : cache.entries) {
        entry.typeInfo = nullptr;
        entry.rType = nullptr;
      }
    }

    int cacheSlot = 0;
    while (cacheSlot < 3) {
      const TypeInfoRTypePair& entry = cache.entries[cacheSlot];
      if (entry.typeInfo == runtimeTypeInfo || (entry.typeInfo && (*entry.typeInfo == *runtimeTypeInfo))) {
        break;
      }
      ++cacheSlot;
    }

    scfa::RType* runtimeType = nullptr;
    if (cacheSlot >= 3) {
      runtimeType = scfa::LookupRType(*runtimeTypeInfo);
      cacheSlot = 2;
    } else {
      runtimeType = cache.entries[cacheSlot].rType;
    }

    for (int slot = cacheSlot; slot > 0; --slot) {
      cache.entries[slot] = cache.entries[slot - 1];
    }

    cache.entries[0].typeInfo = runtimeTypeInfo;
    cache.entries[0].rType = runtimeType;

    std::int32_t baseOffset = 0;
    const bool isDerived = runtimeType->IsDerivedFrom(declaredRuntimeType, &baseOffset);
    SCFA_ASSERT(isDerived);
    if (!isDerived) {
      outRef->mObj = value;
      outRef->mType = runtimeType;
      return outRef;
    }

    outRef->mObj = scfa::CompleteObject(value, baseOffset);
    outRef->mType = runtimeType;
    return outRef;
  }

  struct REntityBlueprintTypeInfoBootstrap
  {
    REntityBlueprintTypeInfoBootstrap()
    {
      (void)moho::register_EFootprintFlagsTypeInfo();
      (void)moho::register_RStringVectorTypeInfo();
      moho::register_REntityBlueprintTypeInfo();
    }
  };

  REntityBlueprintTypeInfoBootstrap gREntityBlueprintTypeInfoBootstrap;
} // namespace

namespace moho
{
  /**
   * Materializes the reflected `EFootprintFlags` enum descriptor.
   */
  void register_EFootprintFlagsTypeInfo()
  {
    (void)AcquireEFootprintFlagsTypeInfo();
  }

  /**
   * Materializes the reflected `vector<string>` descriptor.
   */
  void register_RStringVectorTypeInfo()
  {
    (void)AcquireRStringVectorTypeInfo();
  }

  REntityBlueprintTypeInfo::REntityBlueprintTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(REntityBlueprint), this);
  }

  REntityBlueprintTypeInfo::~REntityBlueprintTypeInfo() = default;

  const char* REntityBlueprintTypeInfo::GetName() const
  {
    return "REntityBlueprint";
  }

  /**
   * Adds `RBlueprint` as the reflected base lane at offset 0.
   */
  void REntityBlueprintTypeInfo::AddBaseRBlueprint(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBase<moho::RBlueprint>(typeInfo);
  }

  /**
   * Registers entity-blueprint reflection fields, version tags.
   */
  void REntityBlueprintTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    scfa::RField* const categoriesField =
      typeInfo->AddField<fa::vector<fa::string>>("Categories", offsetof(REntityBlueprint, mCategories));
    categoriesField->mFlags = 3;
    categoriesField->mDesc = "Named categories that this entity belongs to";
    typeInfo->AddField<fa::string>(
      "ScriptModule", offsetof(REntityBlueprint, mScriptModule), 3, "Module defining entity's class."
    );
    typeInfo->AddField<fa::string>(
      "ScriptClass", offsetof(REntityBlueprint, mScriptClass), 3, "Name of entity's class."
    );
    scfa::RField* const collisionShapeField =
      typeInfo->AddField<moho::ECollisionShape>("CollisionShape", offsetof(REntityBlueprint, mCollisionShape));
    collisionShapeField->mFlags = 3;
    collisionShapeField->mDesc = "Shape to use for collision db, 'None' for no collision.";
    typeInfo->AddField<float>("SizeX", offsetof(REntityBlueprint, mSizeX), 3, "Unit size X");
    typeInfo->AddField<float>("SizeY", offsetof(REntityBlueprint, mSizeY), 3, "Unit size Y");
    typeInfo->AddField<float>("SizeZ", offsetof(REntityBlueprint, mSizeZ), 3, "Unit size Z");
    typeInfo->AddField<float>(
      "AverageDensity",
      offsetof(REntityBlueprint, mAverageDensity),
      3,
      "Unit average density in tons / m^3. (Default is 0.49)"
    );
    typeInfo->AddField<float>(
      "InertiaTensorX", offsetof(REntityBlueprint, mInertiaTensorX), 3, "Component X,X of inertia tensor"
    );
    typeInfo->AddField<float>(
      "InertiaTensorY", offsetof(REntityBlueprint, mInertiaTensorY), 3, "Component Y,Y of inertia tensor"
    );
    typeInfo->AddField<float>(
      "InertiaTensorZ", offsetof(REntityBlueprint, mInertiaTensorZ), 3, "Component Z,Z of inertia tensor"
    );
    typeInfo->AddField<float>(
      "CollisionOffsetX",
      offsetof(REntityBlueprint, mCollisionOffsetX),
      3,
      "Offset collision by this much on the X Axis"
    );
    typeInfo->AddField<float>(
      "CollisionOffsetY",
      offsetof(REntityBlueprint, mCollisionOffsetY),
      3,
      "Offset collision by this much on the Y Axis"
    );
    typeInfo->AddField<float>(
      "CollisionOffsetZ",
      offsetof(REntityBlueprint, mCollisionOffsetZ),
      3,
      "Offset collision by this much on the Z Axis"
    );
    scfa::RField* const footprintField =
      typeInfo->AddField<moho::SFootprint>("Footprint", offsetof(REntityBlueprint, mFootprint));
    footprintField->mFlags = 3;
    footprintField->mDesc = "Unit footprint";
    scfa::RField* const altFootprintField =
      typeInfo->AddField<moho::SFootprint>("AltFootprint", offsetof(REntityBlueprint, mAltFootprint));
    altFootprintField->mFlags = 3;
    altFootprintField->mDesc = "Alternate Unit footprint";
    typeInfo->AddField<int>(
      "DesiredShooterCap",
      offsetof(REntityBlueprint, mDesiredShooterCap),
      3,
      "Set the desired maximum number of shooters taking shots at me"
    );
    typeInfo->AddField<moho::RResId>(
      "StrategicIconName",
      offsetof(REntityBlueprint, mStrategicIconName),
      3,
      "Name of strategic icon to use for this unit"
    );
    typeInfo->AddField<bool>(
      "LifeBarRender", offsetof(REntityBlueprint, mLifeBarRender), 3, "Should render life bar or not."
    );
    typeInfo->AddField<float>(
      "LifeBarOffset", offsetof(REntityBlueprint, mLifeBarOffset), 3, "Vertical offset from unit for lifebar."
    );
    typeInfo->AddField<float>("LifeBarSize", offsetof(REntityBlueprint, mLifeBarSize), 3, "size of lifebar in OGrids.");
    typeInfo->AddField<float>(
      "LifeBarHeight", offsetof(REntityBlueprint, mLifeBarHeight), 3, "height of lifebar in OGrids."
    );
    typeInfo->AddField<float>(
      "SelectionSizeX", offsetof(REntityBlueprint, mSelectionSizeX), 3, "X Size of selection box"
    );
    typeInfo->AddField<float>(
      "SelectionSizeY", offsetof(REntityBlueprint, mSelectionSizeY), 3, "Y Size of selection box"
    );
    typeInfo->AddField<float>(
      "SelectionSizeZ", offsetof(REntityBlueprint, mSelectionSizeZ), 3, "Z Size of selection box"
    );
    typeInfo->AddField<float>(
      "SelectionCenterOffsetX",
      offsetof(REntityBlueprint, mSelectionCenterOffsetX),
      3,
      "X center offset of selection box"
    );
    typeInfo->AddField<float>(
      "SelectionCenterOffsetY",
      offsetof(REntityBlueprint, mSelectionCenterOffsetY),
      3,
      "Y center offset of selection box"
    );
    typeInfo->AddField<float>(
      "SelectionCenterOffsetZ",
      offsetof(REntityBlueprint, mSelectionCenterOffsetZ),
      3,
      "Z center offset of selection box"
    );
    typeInfo->AddField<float>(
      "SelectionYOffset",
      offsetof(REntityBlueprint, mSelectionYOffset),
      3,
      "How far to reduce top of collision box for selection (default 0.5 (half))"
    );
    typeInfo->AddField<float>(
      "SelectionMeshScaleX",
      offsetof(REntityBlueprint, mSelectionMeshScaleX),
      3,
      "Scale the mesh on the X axis by this much when we perform our mouse over entity test"
    );
    typeInfo->AddField<float>(
      "SelectionMeshScaleY",
      offsetof(REntityBlueprint, mSelectionMeshScaleY),
      3,
      "Scale the mesh on the Y axis by this much when we perform our mouse over entity test"
    );
    typeInfo->AddField<float>(
      "SelectionMeshScaleZ",
      offsetof(REntityBlueprint, mSelectionMeshScaleZ),
      3,
      "Scale the mesh on the Z axis by this much when we perform our mouse over entity test"
    );
    typeInfo->AddField<float>(
      "SelectionMeshUseTopAmount",
      offsetof(REntityBlueprint, mSelectionMeshUseTopAmount),
      3,
      "Use this much of the top portion of our mesh for intersection test. Useful for naval stuctures that go deep "
      "into water"
    );
    typeInfo->AddField<float>(
      "SelectionThickness",
      offsetof(REntityBlueprint, mSelectionThickness),
      3,
      "Use this to modify the thickness of the rendered selection indicator for the unit"
    );
    typeInfo->AddField<float>(
      "UseOOBTestZoom",
      offsetof(REntityBlueprint, mUseOOBTestZoom),
      3,
      "Use OOB hit test for this unit when camera is below this zoom level"
    );
    scfa::RField* const strategicIconSortPriorityField = typeInfo->AddField<unsigned char>(
      "StrategicIconSortPriority", offsetof(REntityBlueprint, mStrategicIconSortPriority)
    );
    strategicIconSortPriorityField->mFlags = 3;
    strategicIconSortPriorityField->mDesc = "0 renders on top, 255 on bottom";
  }

  /**
   * Sets `REntityBlueprint` size, registers `RBlueprint` as base metadata,
   * and publishes derived field descriptors.
   */
  void REntityBlueprintTypeInfo::Init()
  {
    size_ = sizeof(REntityBlueprint);
    AddBaseRBlueprint(this);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  void register_REntityBlueprintTypeInfo()
  {
    (void)AcquireREntityBlueprintTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EFootprintFlagsTypeInfo_4663ab,
  moho::register_EFootprintFlagsTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_RStringVectorTypeInfo_4663ab,
  moho::register_RStringVectorTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_REntityBlueprintTypeInfo_4663ab,
  moho::register_REntityBlueprintTypeInfo
)

SCFA_PREREGISTER_INIT(
  AcquireEFootprintFlagsTypeInfo_4663ab,
  AcquireEFootprintFlagsTypeInfo
)
SCFA_PREREGISTER_INIT(
  AcquireRStringVectorTypeInfo_4663ab,
  AcquireRStringVectorTypeInfo
)
