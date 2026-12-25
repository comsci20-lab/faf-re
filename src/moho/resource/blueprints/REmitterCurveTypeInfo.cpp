// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "REmitterCurveTypeInfo.h"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/String.h"
#include "legacy/containers/Vector.h"
#include "moho/resource/blueprints/REmitterBlueprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using CurveTypeInfo = moho::REmitterBlueprintCurveTypeInfo;
  using CurveKeyTypeInfo = moho::REmitterCurveKeyTypeInfo;
  using CurveKeyVector = fa::vector<moho::REmitterCurveKey>;

  class CurveKeyVectorTypeInfo final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~CurveKeyVectorTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;
    /**
     * Returns base lexical text plus reflected vector size for one
     * `fa::vector<moho::REmitterCurveKey>` instance.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;
    void Init() override;
    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
    scfa::RRef SubscriptIndex(void* obj, int ind) const override;
    size_t GetCount(void* obj) const override;
    void SetCount(void* obj, int count) const override;
  };

  struct EmitterCurveValueTriplet
  {
    float X{0.0f};
    float Y{0.0f};
    float Z{0.0f};
  };

  CurveKeyVectorTypeInfo::~CurveKeyVectorTypeInfo() = default;

  /**
   * Builds and caches lexical reflection name `vector<element>` for
   * `fa::vector<moho::REmitterCurveKey>`.
   */
  const char* CurveKeyVectorTypeInfo::GetName() const
  {
    static fa::string cachedName{};
    if (cachedName.empty()) {
      const scfa::RType* const elementType = scfa::RTypeOf<moho::REmitterCurveKey>();
      const char* const elementName = elementType ? elementType->GetName() : "REmitterCurveKey";
      cachedName = scfa::STR_Printf("vector<%s>", elementName);
    }
    return cachedName.c_str();
  }

  /**
   * Returns base lexical text plus reflected vector size for one
   * `fa::vector<moho::REmitterCurveKey>` instance.
   */
  fa::string CurveKeyVectorTypeInfo::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  const scfa::RIndexed* CurveKeyVectorTypeInfo::IsIndexed() const
  {
    return this;
  }

  /**
   * Sets vector type metadata and installs serializer callbacks for
   * `fa::vector<moho::REmitterCurveKey>`.
   */
  void CurveKeyVectorTypeInfo::Init()
  {
    size_ = sizeof(CurveKeyVector);
    version_ = 1;
    serLoadFunc_ = &CurveKeyVectorTypeInfo::SerLoad;
    serSaveFunc_ = &CurveKeyVectorTypeInfo::SerSave;
  }

  /**
   * Reads vector element count, deserializes each `REmitterCurveKey` element,
   * and replaces destination storage with the loaded sequence.
   */
  void CurveKeyVectorTypeInfo::SerLoad(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const
  )
  {
    if (archive == nullptr || objectPtr == 0) {
      return;
    }

    auto* const destination = static_cast<CurveKeyVector*>(objectPtr);
    unsigned int count = 0u;
    archive->ReadCount(&count);

    CurveKeyVector loaded;
    loaded.reserve(count);

    scfa::RType* const elementType = scfa::RTypeOf<moho::REmitterCurveKey>();
    for (unsigned int index = 0u; index < count; ++index) {
      moho::REmitterCurveKey key{};
      scfa::RRef elementOwner{};
      archive->Read(elementType, &key, elementOwner);
      loaded.push_back(key);
    }

    *destination = loaded;
  }

  /**
   * Writes vector size and serializes each `REmitterCurveKey` element using
   * reflected write callbacks.
   */
  void CurveKeyVectorTypeInfo::SerSave(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const ownerRef
  )
  {
    if (archive == nullptr) {
      return;
    }

    const auto* const source = static_cast<const CurveKeyVector*>(objectPtr);
    const unsigned int count = source != nullptr ? static_cast<unsigned int>(source->size()) : 0u;
    archive->WriteUInt(count);

    if (source == nullptr || count == 0u) {
      return;
    }

    const scfa::RType* const elementType = scfa::RTypeOf<moho::REmitterCurveKey>();
    scfa::RRef emptyOwner{};
    const scfa::RRef& effectiveOwner = ownerRef != nullptr ? *ownerRef : emptyOwner;
    for (const moho::REmitterCurveKey& element : *source) {
      archive->Write(elementType, &element, effectiveOwner);
    }
  }

  scfa::RRef CurveKeyVectorTypeInfo::SubscriptIndex(
    void* const obj,
    const int ind
  ) const
  {
    scfa::RRef out{};
    out.mType = scfa::RTypeOf<moho::REmitterCurveKey>();
    out.mObj = nullptr;

    auto* const storage = static_cast<CurveKeyVector*>(obj);
    if (storage == nullptr || ind < 0 || static_cast<std::size_t>(ind) >= storage->size()) {
      return out;
    }

    out.mObj = &(*storage)[static_cast<std::size_t>(ind)];
    return out;
  }

  size_t CurveKeyVectorTypeInfo::GetCount(
    void* const obj
  ) const
  {
    const auto* const storage = static_cast<const CurveKeyVector*>(obj);
    return storage ? storage->size() : 0u;
  }

  void CurveKeyVectorTypeInfo::SetCount(
    void* const obj,
    const int count
  ) const
  {
    if (obj == nullptr || count < 0) {
      return;
    }

    static_cast<CurveKeyVector*>(obj)->resize(static_cast<std::size_t>(count));
  }

  [[nodiscard]] CurveTypeInfo& AcquireREmitterBlueprintCurveTypeInfo()
  {
    static CurveTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] CurveKeyTypeInfo& AcquireREmitterCurveKeyTypeInfo()
  {
    static CurveKeyTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] CurveKeyVectorTypeInfo& AcquireREmitterCurveKeyVectorTypeInfo()
  {
    static CurveKeyVectorTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] scfa::RRef MakeEmitterCurveRef(
    moho::REmitterBlueprintCurve* object
  )
  {
    scfa::RRef out{};
    out.mObj = object;
    out.mType = scfa::RTypeOf<moho::REmitterBlueprintCurve>();
    return out;
  }

  /**
   * Allocates one `REmitterBlueprintCurve`, runs constructor initialization,
   * and returns a typed reflection reference.
   */
  [[nodiscard]] scfa::RRef NewEmitterCurveRef()
  {
    return MakeEmitterCurveRef(new moho::REmitterBlueprintCurve());
  }

  void DeleteEmitterCurveObject(
    void* objectMemory
  )
  {
    delete static_cast<moho::REmitterBlueprintCurve*>(objectMemory);
  }

  void DestructEmitterCurveObject(
    void* objectMemory
  )
  {
    if (!objectMemory) {
      return;
    }

    static_cast<moho::REmitterBlueprintCurve*>(objectMemory)->~REmitterBlueprintCurve();
  }

  [[nodiscard]] scfa::RRef MakeEmitterCurveKeyRef(
    moho::REmitterCurveKey* object
  )
  {
    scfa::RRef out{};
    out.mObj = object;
    out.mType = scfa::RTypeOf<moho::REmitterCurveKey>();
    return out;
  }

  [[nodiscard]] scfa::RRef NewEmitterCurveKeyRef()
  {
    return MakeEmitterCurveKeyRef(new moho::REmitterCurveKey());
  }

  [[nodiscard]] scfa::RRef ConstructEmitterCurveKeyRef(
    void* objectMemory
  )
  {
    if (!objectMemory) {
      return MakeEmitterCurveKeyRef(nullptr);
    }

    auto* const object = new (objectMemory) moho::REmitterCurveKey();
    return MakeEmitterCurveKeyRef(object);
  }

  void DeleteEmitterCurveKeyObject(
    void* objectMemory
  )
  {
    delete static_cast<moho::REmitterCurveKey*>(objectMemory);
  }

  void DestructEmitterCurveKeyObject(
    void* objectMemory
  )
  {
    if (!objectMemory) {
      return;
    }

    static_cast<moho::REmitterCurveKey*>(objectMemory)->~REmitterCurveKey();
  }

  /**
   * Installs `REmitterBlueprintCurve` lifecycle callback lanes on one
   * `scfa::RType` descriptor and returns that descriptor.
   */
  [[nodiscard]] scfa::RType* BindEmitterBlueprintCurveLifecycleCallbacks(
    scfa::RType* const typeInfo
  )
  {
    typeInfo->newRefFunc_ = &NewEmitterCurveRef;
    typeInfo->ctorRefFunc_ = &CurveTypeInfo::CtrRef;
    typeInfo->deleteFunc_ = &DeleteEmitterCurveObject;
    typeInfo->dtrFunc_ = &DestructEmitterCurveObject;
    return typeInfo;
  }

  /**
   * Installs `REmitterCurveKey` lifecycle callback lanes on one
   * `scfa::RType` descriptor and returns that descriptor.
   */
  [[nodiscard]] scfa::RType* BindEmitterCurveKeyLifecycleCallbacks(
    scfa::RType* const typeInfo
  )
  {
    typeInfo->newRefFunc_ = &NewEmitterCurveKeyRef;
    typeInfo->ctorRefFunc_ = &ConstructEmitterCurveKeyRef;
    typeInfo->deleteFunc_ = &DeleteEmitterCurveKeyObject;
    typeInfo->dtrFunc_ = &DestructEmitterCurveKeyObject;
    return typeInfo;
  }

  struct REmitterCurveTypeInfoBootstrap
  {
    REmitterCurveTypeInfoBootstrap()
    {
      (void)moho::register_REmitterBlueprintCurveTypeInfo();
      (void)moho::register_REmitterCurveKeyTypeInfo();
      (void)moho::register_VectorREmitterCurveKeyType();
    }
  };

  REmitterCurveTypeInfoBootstrap gREmitterCurveTypeInfoBootstrap;
} // namespace

namespace moho
{
  REmitterBlueprintCurveTypeInfo::REmitterBlueprintCurveTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(REmitterBlueprintCurve), this);
  }

  REmitterBlueprintCurveTypeInfo::~REmitterBlueprintCurveTypeInfo() = default;

  const char* REmitterBlueprintCurveTypeInfo::GetName() const
  {
    return "REmitterBlueprintCurve";
  }

  void REmitterBlueprintCurveTypeInfo::AddBaseRObject(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBase<scfa::RObject>(typeInfo);
  }

  void REmitterBlueprintCurveTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    typeInfo->AddField<float>("XRange", offsetof(REmitterBlueprintCurve, XRange), 3, "Range of X for this curve.");
    typeInfo->AddField<CurveKeyVector>("Keys", offsetof(REmitterBlueprintCurve, Keys), 3, "Keys for this curve.");
  }

  /**
   * Sets curve type metadata, binds object lifetime callbacks, and publishes
   * `XRange`/`Keys` reflection fields.
   */
  void REmitterBlueprintCurveTypeInfo::Init()
  {
    size_ = sizeof(REmitterBlueprintCurve);
    (void)BindEmitterBlueprintCurveLifecycleCallbacks(this);
    AddBaseRObject(this);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  /**
   * Constructs one `REmitterBlueprintCurve` in caller-provided storage and
   * returns a typed reflection reference for that object.
   */
  scfa::RRef REmitterBlueprintCurveTypeInfo::CtrRef(
    void* const objectStorage
  )
  {
    auto* const curve = scfa::ConstructInStorage<REmitterBlueprintCurve>(objectStorage);

    scfa::RRef curveRef{};
    curveRef = scfa::MakeRRef<moho::REmitterBlueprintCurve>(curve);
    return curveRef;
  }

  REmitterCurveKeyTypeInfo::REmitterCurveKeyTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(REmitterCurveKey), this);
  }

  REmitterCurveKeyTypeInfo::~REmitterCurveKeyTypeInfo() = default;

  const char* REmitterCurveKeyTypeInfo::GetName() const
  {
    return "REmitterCurveKey";
  }

  void REmitterCurveKeyTypeInfo::AddBaseRObject(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBase<scfa::RObject>(typeInfo);
  }

  void REmitterCurveKeyTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    typeInfo->AddField<float>("x", offsetof(REmitterCurveKey, X), 3, "X pos of this curve.");
    typeInfo->AddField<float>("y", offsetof(REmitterCurveKey, Y), 3, "Y pos of this curve.");
    typeInfo->AddField<float>("z", offsetof(REmitterCurveKey, Z), 3, "Z size of this curve.");
  }

  /**
   * Sets curve-key metadata, binds object lifetime callbacks, and publishes
   * `x/y/z` reflection fields.
   */
  void REmitterCurveKeyTypeInfo::Init()
  {
    size_ = sizeof(REmitterCurveKey);
    (void)BindEmitterCurveKeyLifecycleCallbacks(this);
    AddBaseRObject(this);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  void register_REmitterBlueprintCurveTypeInfo()
  {
    (void)AcquireREmitterBlueprintCurveTypeInfo();
  }

  void register_REmitterCurveKeyTypeInfo()
  {
    (void)AcquireREmitterCurveKeyTypeInfo();
  }

  /**
   * Constructs/preregisters RTTI for `vector<REmitterCurveKey>`.
   */
  scfa::RType* preregister_VectorREmitterCurveKeyType()
  {
    auto* const typeInfo = &AcquireREmitterCurveKeyVectorTypeInfo();
    scfa::PreRegisterRType(typeid(fa::vector<REmitterCurveKey>), typeInfo);
    return typeInfo;
  }

  /**
   * Registers `vector<REmitterCurveKey>` reflection and installs `atexit`
   * teardown.
   */
  void register_VectorREmitterCurveKeyType()
  {
    (void)preregister_VectorREmitterCurveKeyType();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_REmitterBlueprintCurveTypeInfo_399a30,
  moho::register_REmitterBlueprintCurveTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_REmitterCurveKeyTypeInfo_399a30,
  moho::register_REmitterCurveKeyTypeInfo
)

SCFA_PREREGISTER_INIT(
  preregister_VectorREmitterCurveKeyType_399a30,
  moho::preregister_VectorREmitterCurveKeyType
)
SCFA_PREREGISTER_INIT(
  register_VectorREmitterCurveKeyType_399a30,
  moho::register_VectorREmitterCurveKeyType
)
