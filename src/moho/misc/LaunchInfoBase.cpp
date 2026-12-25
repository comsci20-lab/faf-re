// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/LaunchInfoBase.h"

#include <array>
#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>
#include <utility>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/time/Timer.h"
#include "scfa/core/utils/Global.h"
#include "moho/sim/STIMap.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  using ArmyLaunchInfoVector = fa::vector<moho::ArmyLaunchInfo>;

  class ArmyLaunchInfoVectorTypeInfo final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~ArmyLaunchInfoVectorTypeInfo() override;

    /**
     * Lazily builds and returns the reflected type name for
     * `vector<ArmyLaunchInfo>`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Formats base lexical text with indexed element count.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    /**
     * Returns indexed-view support for `vector<ArmyLaunchInfo>`.
     */
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    /**
     * Sets reflected size/version lanes and wires vector serialization
     * callbacks for `ArmyLaunchInfo`.
     */
    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;

    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
  };

  [[nodiscard]] const scfa::RRef& NullOwnerRef()
  {
    static const scfa::RRef kNullOwner{nullptr, nullptr};
    return kNullOwner;
  }

  moho::ArmyLaunchInfoTypeInfo gArmyLaunchInfoTypeInfo;
  ArmyLaunchInfoVectorTypeInfo gArmyLaunchInfoVectorTypeInfo;
  moho::LaunchInfoBaseTypeInfo gLaunchInfoBaseTypeInfo;

  moho::LaunchInfoNewSerializer gLaunchInfoNewSerializer;

  bool gArmyLaunchInfoTypeRegistered = false;
  bool gArmyLaunchInfoVectorTypeRegistered = false;
  scfa::RType* gArmyLaunchInfoVectorType = nullptr;

  [[nodiscard]] moho::LaunchInfoNewTypeInfo& AcquireLaunchInfoNewTypeInfo()
  {
    static moho::LaunchInfoNewTypeInfo sInstance;
    return sInstance;
  }

  /**
   * Startup lane that preregisters reflected RTTI metadata for
   * `ArmyLaunchInfo`.
   */
  [[nodiscard]] scfa::RType* RegisterArmyLaunchInfoTypeInfoStartup()
  {
    if (!gArmyLaunchInfoTypeRegistered) {
      scfa::PreRegisterRType(typeid(moho::ArmyLaunchInfo), &gArmyLaunchInfoTypeInfo);
      gArmyLaunchInfoTypeRegistered = true;
    }

    return &gArmyLaunchInfoTypeInfo;
  }

  /**
   * Lazily resolves and caches RTTI metadata for
   * `fa::vector<moho::ArmyLaunchInfo>`.
   */
  [[nodiscard]] scfa::RType* ResolveArmyLaunchInfoVectorTypeFast()
  {
    scfa::RType* type = gArmyLaunchInfoVectorType;
    if (!type) {
      type = scfa::LookupRType(typeid(ArmyLaunchInfoVector));
      gArmyLaunchInfoVectorType = type;
    }
    return type;
  }

  [[nodiscard]] scfa::RType* ResolveArmyLaunchInfoVectorType()
  {
    (void)RegisterArmyLaunchInfoTypeInfoStartup();

    if (!gArmyLaunchInfoVectorTypeRegistered) {
      (void)moho::preregister_ArmyLaunchInfoVectorTypeStartup();
    }

    scfa::RType* type = ResolveArmyLaunchInfoVectorTypeFast();
    if (!type) {
      type = scfa::REF_FindTypeNamed("vector<ArmyLaunchInfo>");
      if (!type) {
        type = scfa::REF_FindTypeNamed("vector<Moho::ArmyLaunchInfo>");
      }
      gArmyLaunchInfoVectorType = type;
    }
    return type;
  }

  [[nodiscard]] scfa::RType* ResolveLaunchInfoNewType()
  {
    (void)AcquireLaunchInfoNewTypeInfo();
    return scfa::LookupRType(typeid(moho::LaunchInfoNew));
  }

  /**
   * Wires the reflected `LaunchInfoNew` constructor and destructor callback
   * lanes into an initialized `scfa::RType` descriptor.
   */
  void InitializeLaunchInfoNewTypeInfoCallbacks(
    scfa::RType* const typeInfo
  )
  {
    SCFA_ASSERT(typeInfo != nullptr);
    if (!typeInfo) {
      return;
    }

    typeInfo->newRefFunc_ = &moho::LaunchInfoNewTypeInfo::NewRef;
    typeInfo->deleteFunc_ = &moho::LaunchInfoNewTypeInfo::Delete;
    typeInfo->ctorRefFunc_ = &moho::LaunchInfoNewTypeInfo::CtrRef;
    typeInfo->dtrFunc_ = &moho::LaunchInfoNewTypeInfo::Destruct;
  }

  /**
   * Lazily resolves `ArmyLaunchInfo` reflection type and dispatches one
   * archive read for the provided object lane.
   */
  void ReadArmyLaunchInfoReflectedObject(
    scfa::ReadArchive* const archive,
    void* const object,
    const scfa::RRef& ownerRef
  )
  {
    scfa::RType* type = moho::ArmyLaunchInfo::sType;
    if (!type) {
      type = scfa::LookupRType(typeid(moho::ArmyLaunchInfo));
      moho::ArmyLaunchInfo::sType = type;
    }
    archive->Read(type, object, ownerRef);
  }

  /**
   * Lazily resolves `ArmyLaunchInfo` reflection type and dispatches one
   * archive write for the provided object lane.
   */
  void WriteArmyLaunchInfoReflectedObject(
    scfa::WriteArchive* const archive,
    const void* const object,
    const scfa::RRef& ownerRef
  )
  {
    scfa::RType* type = moho::ArmyLaunchInfo::sType;
    if (!type) {
      type = scfa::LookupRType(typeid(moho::ArmyLaunchInfo));
      moho::ArmyLaunchInfo::sType = type;
    }
    archive->Write(type, object, ownerRef);
  }

  /**
   * Lazily resolves `LaunchInfoBase` reflection type and dispatches one
   * archive read for the provided object lane.
   */
  void ReadLaunchInfoBaseReflectedObject(
    scfa::ReadArchive* const archive,
    void* const object,
    const scfa::RRef& ownerRef
  )
  {
    scfa::RType* type = moho::LaunchInfoBase::sType;
    if (!type) {
      type = scfa::LookupRType(typeid(moho::LaunchInfoBase));
      moho::LaunchInfoBase::sType = type;
    }
    archive->Read(type, object, ownerRef);
  }

  /**
   * Lazily resolves `LaunchInfoBase` reflection type and dispatches one
   * archive write for the provided object lane.
   */
  void WriteLaunchInfoBaseReflectedObject(
    scfa::WriteArchive* const archive,
    const void* const object,
    const scfa::RRef& ownerRef
  )
  {
    scfa::RType* type = moho::LaunchInfoBase::sType;
    if (!type) {
      type = scfa::LookupRType(typeid(moho::LaunchInfoBase));
      moho::LaunchInfoBase::sType = type;
    }
    archive->Write(type, object, ownerRef);
  }

  /**
   * Lazily resolves `vector<string>` reflection type and dispatches one archive
   * read for the provided object lane.
   */
  void ReadStringVectorReflectedObject(
    scfa::ReadArchive* const archive,
    void* const object,
    const scfa::RRef& ownerRef
  )
  {
    scfa::RType* const type = scfa::RTypeOf<fa::vector<fa::string>>();
    archive->Read(type, object, ownerRef);
  }

  /**
   * Lazily resolves `vector<string>` reflection type and dispatches one archive
   * write for the provided object lane.
   */
  void WriteStringVectorReflectedObject(
    scfa::WriteArchive* const archive,
    const void* const object,
    const scfa::RRef& ownerRef
  )
  {
    scfa::RType* const type = scfa::RTypeOf<fa::vector<fa::string>>();
    archive->Write(type, object, ownerRef);
  }

  ArmyLaunchInfoVectorTypeInfo::~ArmyLaunchInfoVectorTypeInfo() = default;

  /**
   * Builds `vector<ArmyLaunchInfo>` once and returns it.
   */
  const char* ArmyLaunchInfoVectorTypeInfo::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("vector<%s>", scfa::RTypeOf<moho::ArmyLaunchInfo>()->GetName());
    return sName.c_str();
  }

  fa::string ArmyLaunchInfoVectorTypeInfo::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  const scfa::RIndexed* ArmyLaunchInfoVectorTypeInfo::IsIndexed() const
  {
    return this;
  }

  void ArmyLaunchInfoVectorTypeInfo::Init()
  {
    size_ = sizeof(ArmyLaunchInfoVector);
    version_ = 1;
    serLoadFunc_ = &ArmyLaunchInfoVectorTypeInfo::SerLoad;
    serSaveFunc_ = &ArmyLaunchInfoVectorTypeInfo::SerSave;
  }

  scfa::RRef ArmyLaunchInfoVectorTypeInfo::SubscriptIndex(
    void* const obj,
    const int ind
  ) const
  {
    scfa::RRef out{};
    auto* const vectorStorage = static_cast<ArmyLaunchInfoVector*>(obj);
    moho::ArmyLaunchInfo* element = nullptr;
    if (vectorStorage != nullptr && !vectorStorage->empty()) {
      element = &((*vectorStorage)[static_cast<std::size_t>(ind)]);
    }
    scfa::RRef_ArmyLaunchInfo(&out, element);
    return out;
  }

  size_t ArmyLaunchInfoVectorTypeInfo::GetCount(
    void* const obj
  ) const
  {
    const auto* const vectorStorage = static_cast<const ArmyLaunchInfoVector*>(obj);
    return vectorStorage ? vectorStorage->size() : 0u;
  }

  void ArmyLaunchInfoVectorTypeInfo::SetCount(
    void* const obj,
    const int count
  ) const
  {
    auto* const vectorStorage = static_cast<ArmyLaunchInfoVector*>(obj);
    if (!vectorStorage) {
      return;
    }

    vectorStorage->resize(static_cast<std::size_t>(count), moho::ArmyLaunchInfo{});
  }

  void ArmyLaunchInfoVectorTypeInfo::SerLoad(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const
  )
  {
    auto* const vectorStorage = static_cast<ArmyLaunchInfoVector*>(objectPtr);
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(vectorStorage != nullptr);
    if (!archive || !vectorStorage) {
      return;
    }

    unsigned int itemCount = 0;
    archive->ReadCount(&itemCount);

    ArmyLaunchInfoVector loaded;
    const std::size_t targetCount = static_cast<std::size_t>(itemCount);
    if (targetCount > 0u) {
      loaded.reserve(targetCount);
      // reserve() has already sized capacity to exactly targetCount, so this
      // resize takes _Insert_n's in-place branch and does not reallocate.
      loaded.resize(targetCount, moho::ArmyLaunchInfo{});
    }
    const scfa::RRef owner = NullOwnerRef();
    for (unsigned int i = 0; i < itemCount; ++i) {
      ReadArmyLaunchInfoReflectedObject(archive, &loaded[static_cast<std::size_t>(i)], owner);
    }

    *vectorStorage = std::move(loaded);
  }

  void ArmyLaunchInfoVectorTypeInfo::SerSave(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const ownerRef
  )
  {
    const auto* const vectorStorage = static_cast<const ArmyLaunchInfoVector*>(objectPtr);
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    const unsigned int itemCount = vectorStorage ? static_cast<unsigned int>(vectorStorage->size()) : 0u;
    archive->WriteUInt(itemCount);
    if (!vectorStorage || itemCount == 0u) {
      return;
    }

    const scfa::RRef& owner = ownerRef ? *ownerRef : NullOwnerRef();
    for (const moho::ArmyLaunchInfo& item : *vectorStorage) {
      WriteArmyLaunchInfoReflectedObject(archive, &item, owner);
    }
  }

  bool gLaunchInfoBaseTypeRegistered = false;

  /**
   * Out-of-line specialization of
   * `fa::vector<ArmyLaunchInfo>::push_back(const ArmyLaunchInfo&)`. When the
   * vector still has capacity headroom it copy-constructs `entry` into the
   * `last_` slot via the `BVIntSet` copy ctor and bumps `last_`. When the
   * vector is full it forwards into the `_Insert_n` reallocation/grow path,
   * which copies the prior range, inserts the new entry, then releases the old
   * buffer.
   */
} // namespace
  // header declarations (these helpers are referenced by name from SessionStartup
  // and the LaunchInfoBase reflection type-info; the header puts them in
  // `namespace moho`, so the definitions must live there too).

namespace moho
{
  void AppendArmyLaunchInfo(
    fa::vector<ArmyLaunchInfo>& armyLaunchInfo,
    const ArmyLaunchInfo& entry
  )
  {
    armyLaunchInfo.push_back(entry);
  }

} // namespace moho

namespace
{

  // `moho::ArmyLaunchInfo` declares only a default constructor
  // (LaunchInfoBase.h), so its copy constructor and copy-assignment operator
  // are compiler-synthesized -- memberwise over the single `mUnitSources`
  // (`BVIntSet`) field -- and `BVIntSet::BVIntSet(const BVIntSet&)` /
  // `BVIntSet::operator=` (BVIntSet.cpp) already perform exactly the sequence
  // those thirteen functions open-coded.
  // real source-level instantiation site is `LaunchInfoNew`'s clone path
  // (`createdInfo->mArmyLaunchInfo = mArmyLaunchInfo;`).

  /**
   * Startup lane that preregisters reflected RTTI metadata for
   * `LaunchInfoBase`.
   */
  [[nodiscard]] scfa::RType* EnsureLaunchInfoBaseTypeRegistered()
  {
    if (gLaunchInfoBaseTypeRegistered) {
      return &gLaunchInfoBaseTypeInfo;
    }

    scfa::PreRegisterRType(typeid(moho::LaunchInfoBase), &gLaunchInfoBaseTypeInfo);
    gLaunchInfoBaseTypeRegistered = true;
    return &gLaunchInfoBaseTypeInfo;
  }

  struct LaunchInfoNewTypeInfoBootstrap
  {
    LaunchInfoNewTypeInfoBootstrap()
    {
      moho::register_LaunchInfoNewTypeInfo();
    }
  };

  [[maybe_unused]] LaunchInfoNewTypeInfoBootstrap gLaunchInfoNewTypeInfoBootstrap;
} // namespace

namespace moho
{
  scfa::RType* ArmyLaunchInfo::sType = nullptr;
  scfa::RType* LaunchInfoBase::sType = nullptr;
  scfa::RType* LaunchInfoNew::sType = nullptr;

  /**
   * Constructs/preregisters RTTI metadata for `vector<ArmyLaunchInfo>`.
   */
  scfa::RType* preregister_ArmyLaunchInfoVectorTypeStartup()
  {
    auto* const typeInfo = &gArmyLaunchInfoVectorTypeInfo;
    scfa::PreRegisterRType(typeid(ArmyLaunchInfoVector), typeInfo);
    gArmyLaunchInfoVectorTypeRegistered = true;
    return typeInfo;
  }

  ArmyLaunchInfoTypeInfo::~ArmyLaunchInfoTypeInfo() = default;

  const char* ArmyLaunchInfoTypeInfo::GetName() const
  {
    return "ArmyLaunchInfo";
  }

  void ArmyLaunchInfoTypeInfo::Init()
  {
    size_ = sizeof(ArmyLaunchInfo);
    scfa::RType::Init();
    Finish();
  }

  LaunchInfoNewTypeInfo::LaunchInfoNewTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(LaunchInfoNew), this);
  }

  LaunchInfoNewTypeInfo::~LaunchInfoNewTypeInfo() = default;

  const char* LaunchInfoNewTypeInfo::GetName() const
  {
    return "LaunchInfoNew";
  }

  void LaunchInfoNewTypeInfo::Init()
  {
    size_ = sizeof(LaunchInfoNew);
    scfa::RType::Init();
    InitializeLaunchInfoNewTypeInfoCallbacks(this);
    AddBase_LaunchInfoBase(this);
    Finish();
  }

  void __stdcall LaunchInfoNewTypeInfo::AddBase_LaunchInfoBase(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* baseType = LaunchInfoBase::sType;
    if (!baseType) {
      baseType = scfa::LookupRType(typeid(LaunchInfoBase));
      LaunchInfoBase::sType = baseType;
    }

    SCFA_ASSERT(typeInfo != nullptr);
    SCFA_ASSERT(baseType != nullptr);
    if (!typeInfo || !baseType) {
      return;
    }

    scfa::AddReflectedBaseType(typeInfo, baseType);
  }

  scfa::RRef LaunchInfoNewTypeInfo::NewRef()
  {
    auto* const object = new LaunchInfoNew();
    return scfa::RRef{object, ResolveLaunchInfoNewType()};
  }

  scfa::RRef LaunchInfoNewTypeInfo::CtrRef(
    void* const objectStorage
  )
  {
    auto* const object = static_cast<LaunchInfoNew*>(objectStorage);
    if (object) {
      new (object) LaunchInfoNew();
    }
    return scfa::RRef{object, ResolveLaunchInfoNewType()};
  }

  void LaunchInfoNewTypeInfo::Delete(
    void* const objectStorage
  )
  {
    delete static_cast<LaunchInfoNew*>(objectStorage);
  }

  void LaunchInfoNewTypeInfo::Destruct(
    void* const objectStorage
  )
  {
    auto* const object = static_cast<LaunchInfoNew*>(objectStorage);
    if (!object) {
      return;
    }

    object->~LaunchInfoNew();
  }

  scfa::RType* LaunchInfoBase::StaticGetClass()
  {
    (void)EnsureLaunchInfoBaseTypeRegistered();
    if (!sType) {
      sType = scfa::LookupRType(typeid(LaunchInfoBase));
    }
    return sType;
  }

  /**
   * Initializes launch-info base runtime ownership and metadata lanes.
   */
  LaunchInfoBase::LaunchInfoBase()
    : mGameRules(nullptr)
    , mMap(nullptr)
    , mGameMods()
    , mScenarioInfo()
    , mArmyLaunchInfo()
    , mCommandSources()
    , mLanguage()
    , mCheatsEnabled(false)
  {}

  /**
   * Initializes the embedded `BVIntSet` lane used by `ArmyLaunchInfo` to its
   * empty inline-storage state.
   */
  ArmyLaunchInfo::ArmyLaunchInfo()
    : mUnitSources()
  {}

  LaunchInfoBase::~LaunchInfoBase()
  {
    if (mMap != nullptr) {
      delete mMap;
      mMap = nullptr;
    }
  }

  /**
   * Base implementation returns no "new game" launch descriptor.
   */
  LaunchInfoNew* LaunchInfoBase::GetNew()
  {
    return nullptr;
  }

  /**
   * Base implementation returns no "load game" launch descriptor.
   */
  LaunchInfoLoad* LaunchInfoBase::GetLoad()
  {
    return nullptr;
  }

  /**
   * Initializes "new game" launch-info derived lanes.
   */
  LaunchInfoNew::LaunchInfoNew()
    : LaunchInfoBase()
    , mProps(nullptr)
    , mStrVec()
    , mInitSeed(0)
  {}

  LaunchInfoNew::~LaunchInfoNew() = default;

  LaunchInfoNew* LaunchInfoNew::GetNew()
  {
    return this;
  }

  /**
   * Allocates and populates a new LaunchInfoNew shared object from this source.
   */
  void LaunchInfoNew::Create(
    std::shared_ptr<void>& outCreated
  )
  {
    LaunchInfoNew* const createdInfo = new LaunchInfoNew();
    createdInfo->mGameMods = mGameMods;
    createdInfo->mScenarioInfo = mScenarioInfo;
    createdInfo->mArmyLaunchInfo = mArmyLaunchInfo;
    createdInfo->mCommandSources.v4 = mCommandSources.v4;
    createdInfo->mCommandSources.mOriginalSource = mCommandSources.mOriginalSource;
    createdInfo->mLanguage = mLanguage;
    createdInfo->mCheatsEnabled = mCheatsEnabled;
    createdInfo->mStrVec = mStrVec;
    createdInfo->mInitSeed = static_cast<std::int32_t>(scfa::time::GetSystemTimer().ElapsedCycles());

    outCreated.reset();
    outCreated = std::shared_ptr<LaunchInfoNew>(createdInfo);
  }

  void LaunchInfoNew::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    scfa::RRef baseOwner{};
    ReadLaunchInfoBaseReflectedObject(archive, static_cast<LaunchInfoBase*>(this), baseOwner);

    scfa::RRef stringVectorOwner{};
    ReadStringVectorReflectedObject(archive, &mStrVec, stringVectorOwner);

    unsigned int seed = 0;
    archive->ReadUInt(&seed);
    mInitSeed = static_cast<std::int32_t>(seed);
  }

  void LaunchInfoNew::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    scfa::RRef baseOwner{};
    WriteLaunchInfoBaseReflectedObject(archive, static_cast<const LaunchInfoBase*>(this), baseOwner);

    scfa::RRef stringVectorOwner{};
    WriteStringVectorReflectedObject(archive, &mStrVec, stringVectorOwner);

    archive->WriteUInt(static_cast<unsigned int>(mInitSeed));
  }

  /**
   * Initializes "load game" launch-info derived lanes.
   */
  LaunchInfoLoad::LaunchInfoLoad()
    : LaunchInfoBase()
    , mReadArchive(nullptr)
    , mLoadSessionData()
    , mSharedLaunchInfo()
  {}

  /**
   * Releases shared session payload lanes and owned props object.
   */
  LaunchInfoLoad::~LaunchInfoLoad()
  {
    mSharedLaunchInfo.reset();
    mLoadSessionData.reset();
    delete mReadArchive;
    mReadArchive = nullptr;
  }

  LaunchInfoLoad* LaunchInfoLoad::GetLoad()
  {
    return this;
  }

  /**
   * Returns retained shared payload lane for session creation.
   */
  void LaunchInfoLoad::Create(
    std::shared_ptr<void>& outCreated
  )
  {
    outCreated = std::static_pointer_cast<void>(mSharedLaunchInfo);
  }

  void register_LaunchInfoNewTypeInfo()
  {
    (void)AcquireLaunchInfoNewTypeInfo();
  }

  LaunchInfoBaseTypeInfo::~LaunchInfoBaseTypeInfo() = default;

  const char* LaunchInfoBaseTypeInfo::GetName() const
  {
    return "LaunchInfoBase";
  }

  void LaunchInfoBaseTypeInfo::Init()
  {
    size_ = sizeof(LaunchInfoBase);
    scfa::RType::Init();
    Finish();
  }
} // namespace moho

namespace scfa
{
  /**
   * Builds an `RRef` for `LaunchInfoBase*`, upcasting derived launch-info
   * objects to their complete-object pointer when needed.
   */
  RRef* RRef_LaunchInfoBase(
    RRef* outRef,
    moho::LaunchInfoBase* value
  )
  {
    if (!outRef) {
      return nullptr;
    }

    scfa::RType* const baseType = moho::LaunchInfoBase::StaticGetClass();
    outRef->mObj = value;
    outRef->mType = baseType;

    if (!value || !baseType) {
      return outRef;
    }

    scfa::RType* dynamicType = baseType;
    try {
      dynamicType = scfa::LookupRType(typeid(*value));
    } catch (...) {
      dynamicType = baseType;
    }

    std::int32_t baseOffset = 0;
    const bool isDerived = dynamicType->IsDerivedFrom(baseType, &baseOffset);
    SCFA_ASSERT(isDerived);
    if (!isDerived) {
      outRef->mObj = value;
      outRef->mType = dynamicType;
      return outRef;
    }

    outRef->mObj = scfa::CompleteObject(value, baseOffset);
    outRef->mType = dynamicType;
    return outRef;
  }
} // namespace scfa

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_LaunchInfoNewTypeInfo_05cb74,
  moho::register_LaunchInfoNewTypeInfo
)

SCFA_PREREGISTER_INIT(
  preregister_ArmyLaunchInfoVectorTypeStartup_05cb74,
  moho::preregister_ArmyLaunchInfoVectorTypeStartup
)

SCFA_PREREGISTER_INIT(
  RegisterArmyLaunchInfoTypeInfoStartup_05cb74,
  RegisterArmyLaunchInfoTypeInfoStartup
)
SCFA_PREREGISTER_INIT(
  EnsureLaunchInfoBaseTypeRegistered_05cb74,
  EnsureLaunchInfoBaseTypeRegistered
)

namespace moho
{
  /**
   * Loads LaunchInfoBase fields in archive order: game-mods text, scenario-info text, army launch info, command-source
   * control lanes, language, and cheat flag.
   */
  void LaunchInfoBase::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->ReadString(&mGameMods);
    archive->ReadString(&mScenarioInfo);

    scfa::RType* const vectorType = ResolveArmyLaunchInfoVectorType();
    archive->Read(vectorType, &mArmyLaunchInfo, NullOwnerRef());

    archive->ReadInt(&mCommandSources.v4);
    archive->ReadInt(&mCommandSources.mOriginalSource);
    archive->ReadString(&mLanguage);
    archive->ReadBool(&mCheatsEnabled);
  }

  /**
   * Saves LaunchInfoBase fields in the same order as the load callback.
   */
  void LaunchInfoBase::MemberSerialize(
    scfa::WriteArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->WriteString(&mGameMods);
    archive->WriteString(&mScenarioInfo);

    scfa::RType* const vectorType = ResolveArmyLaunchInfoVectorType();
    archive->Write(vectorType, &mArmyLaunchInfo, NullOwnerRef());

    archive->WriteInt(mCommandSources.v4);
    archive->WriteInt(mCommandSources.mOriginalSource);
    archive->WriteString(&mLanguage);
    archive->WriteBool(mCheatsEnabled);
  }
} // namespace moho

namespace moho
{
  struct LaunchInfoBaseSerializer : scfa::SerSaveLoadHelper<LaunchInfoBase>
  {};
} // namespace moho

namespace
{
  moho::LaunchInfoBaseSerializer gLaunchInfoBaseSerializer;
} // namespace

namespace moho
{
  struct ArmyLaunchInfoSerializer : scfa::SerSaveLoadHelper<ArmyLaunchInfo>
  {};
} // namespace moho

namespace
{
  moho::ArmyLaunchInfoSerializer gArmyLaunchInfoSerializer;
} // namespace
