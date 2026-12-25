// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/reflection/Reflection.h"
#include "moho/ai/IFormationInstanceCountedPtrReflection.h"

#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/utils/Global.h"
#include "moho/ai/EFormationdStatusTypeInfo.h"
#include "moho/unit/Broadcaster.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using CountedPtrType = moho::RCountedPtrType<moho::IFormationInstance>;
  constexpr std::uint32_t kTypeCacheInitMask = 0x1u;
  constexpr std::int32_t kIsDerivedAssertLine = 458;
  constexpr const char* kIsDerivedAssertExpr = "isDer";
  constexpr const char* kReflectionHeaderPath = __FILE__;

  struct RTypeCacheEntry
  {
    const std::type_info* mTypeInfo;
    scfa::RType* mType;
  };

  struct IFormationInstanceTypeCache
  {
    std::uint32_t mGuard;
    RTypeCacheEntry mEntries[3];
  };

  thread_local IFormationInstanceTypeCache gIFormationInstanceTypeCache{};

  using FormationStatusBroadcaster = moho::Broadcaster<moho::EFormationdStatus>;

  void EnsureIFormationInstanceTypeCacheInitialized(
    IFormationInstanceTypeCache& cache
  )
  {
    if ((cache.mGuard & kTypeCacheInitMask) != 0u) {
      return;
    }

    cache.mGuard |= kTypeCacheInitMask;
    for (RTypeCacheEntry& entry : cache.mEntries) {
      entry.mTypeInfo = nullptr;
      entry.mType = nullptr;
    }
  }

  [[nodiscard]] bool TypeInfosMatch(
    const std::type_info* const lhs,
    const std::type_info* const rhs
  )
  {
    return lhs == rhs || (lhs != nullptr && rhs != nullptr && (*lhs == *rhs));
  }

  [[nodiscard]] moho::IFormationInstance* const* AsSlot(
    void* obj
  ) noexcept
  {
    return static_cast<moho::IFormationInstance**>(obj);
  }

  [[nodiscard]] scfa::RRef MakeIFormationInstanceRef(
    moho::IFormationInstance* value
  )
  {
    scfa::RRef out{};
    scfa::RRef_IFormationInstance(&out, value);
    return out;
  }

  [[nodiscard]] moho::IFormationInstance* ReadPointerWeakIFormationInstance(
    scfa::ReadArchive* archive,
    const scfa::RRef& ownerRef
  )
  {
    // An instance only commands refer to has no owner, and left unowned
    // `ReadArchive::EndSection` would delete it.
    moho::IFormationInstance* instance = nullptr;
    (void)archive->ReadPointerWeak_IFormationInstance(&instance, &ownerRef);
    return instance;
  }

  [[nodiscard]] CountedPtrType& GetCountedPtrType() noexcept
  {
    static CountedPtrType sInstance;
    return sInstance;
  }
} // namespace

namespace scfa
{
  /**
   * Builds a reflected reference for `IFormationInstance*` and normalizes the
   * object pointer to the runtime-derived base lane.
   */
  RRef* RRef_IFormationInstance(
    RRef* const out,
    moho::IFormationInstance* const value
  )
  {
    SCFA_ASSERT(out != nullptr);

    scfa::RType* baseType = moho::IFormationInstance::sType;
    if (!baseType) {
      baseType = scfa::LookupRType(typeid(moho::IFormationInstance));
      moho::IFormationInstance::sType = baseType;
    }

    if (!value || typeid(*value) == typeid(moho::IFormationInstance)) {
      out->mType = baseType;
      out->mObj = value;
      return out;
    }

    const std::type_info* const dynamicTypeInfo = &typeid(*value);
    EnsureIFormationInstanceTypeCacheInitialized(gIFormationInstanceTypeCache);

    std::size_t cacheIndex = 0;
    while (cacheIndex < 3) {
      const RTypeCacheEntry& entry = gIFormationInstanceTypeCache.mEntries[cacheIndex];
      if (TypeInfosMatch(entry.mTypeInfo, dynamicTypeInfo)) {
        break;
      }
      ++cacheIndex;
    }

    scfa::RType* dynamicType = nullptr;
    if (cacheIndex < 3) {
      dynamicType = gIFormationInstanceTypeCache.mEntries[cacheIndex].mType;
    } else {
      dynamicType = scfa::LookupRType(*dynamicTypeInfo);
      cacheIndex = 2;
    }

    if (cacheIndex != 0) {
      for (std::size_t i = cacheIndex; i > 0; --i) {
        gIFormationInstanceTypeCache.mEntries[i] = gIFormationInstanceTypeCache.mEntries[i - 1];
      }

      gIFormationInstanceTypeCache.mEntries[0].mTypeInfo = dynamicTypeInfo;
      gIFormationInstanceTypeCache.mEntries[0].mType = dynamicType;
    }

    if (!dynamicType) {
      dynamicType = baseType;
    }

    std::int32_t baseOffset = 0;
    if (!dynamicType->IsDerivedFrom(baseType, &baseOffset)) {
      scfa::HandleAssertFailure(kIsDerivedAssertExpr, kIsDerivedAssertLine, kReflectionHeaderPath);
    }

    out->mType = dynamicType;
    out->mObj = scfa::CompleteObject(value, baseOffset);
    return out;
  }
} // namespace scfa

namespace moho
{
  /**
   * Nothing of its own.
   */
  IFormationInstance::IFormationInstance() = default;

  /**
   * Unlinks the `Broadcaster<EFormationdStatus>` base from its listener ring. The unlink itself is the `Broadcaster`
   * base's `~TDatListItem`; the body is empty.
   */
  IFormationInstance::~IFormationInstance() = default;

  namespace
  {
    /**
     * Constructs the static `RPointerType<IFormationInstance>` descriptor on first use and pre-registers it under the
     * `IFormationInstance*` type-info key so subsequent `LookupRType` queries from the lazy `GetPointerType` lane.
     */
    void PreregisterIFormationInstancePointerType()
    {
      static scfa::RPointerType<moho::IFormationInstance> sDescriptor;
      scfa::PreRegisterRType(typeid(moho::IFormationInstance*), &sDescriptor);
    }
  } // namespace

  /**
   * On first call, constructs and pre-registers the static `RPointerType<IFormationInstance>` descriptor. After that,
   * lazily caches the `LookupRType(typeid(IFormationInstance*))` result in `sPointerType` and returns it.
   */
  scfa::RType* IFormationInstance::GetPointerType()
  {
    static const bool sOnceInit = []() {
      PreregisterIFormationInstancePointerType();
      return true;
    }();
    (void)sOnceInit;

    scfa::RType* cached = sPointerType;
    if (!cached) {
      cached = scfa::LookupRType(typeid(moho::IFormationInstance*));
      sPointerType = cached;
    }

    return cached;
  }

  /**
   * Loads reflected `Broadcaster<EFormationdStatus>` payload from archive into
   * this instance's broadcaster base subobject.
   */
  void IFormationInstance::MemberDeserialize(
    IFormationInstance* const object,
    scfa::ReadArchive* const archive
  )
  {
    if (archive == nullptr) {
      return;
    }

    const scfa::RRef ownerRef{};
    archive->Read(
      scfa::RTypeOf<FormationStatusBroadcaster>(), static_cast<FormationStatusBroadcaster*>(object), ownerRef
    );
  }

  /**
   * Saves reflected `Broadcaster<EFormationdStatus>` payload from this instance's broadcaster base subobject into
   * archive. Same base upcast as `MemberDeserialize`.
   */
  void IFormationInstance::MemberSerialize(
    const IFormationInstance* const object,
    scfa::WriteArchive* const archive
  )
  {
    if (archive == nullptr) {
      return;
    }

    const scfa::RRef ownerRef{};
    archive->Write(
      scfa::RTypeOf<FormationStatusBroadcaster>(), static_cast<const FormationStatusBroadcaster*>(object), ownerRef
    );
  }

  /**
   * Constructs the descriptor and preregisters it for `CountedPtr<IFormationInstance>`
   * RTTI lookup.
   */
  RCountedPtrType<moho::IFormationInstance>::RCountedPtrType()
    : scfa::RType()
    , scfa::RIndexed()
  {
    scfa::PreRegisterRType(typeid(moho::CountedPtr<moho::IFormationInstance>), this);
  }

  RCountedPtrType<moho::IFormationInstance>::~RCountedPtrType() = default;

  /**
   * Builds `CountedPtr<IFormationInstance>` once from the pointee type's name
   * and returns it.
   */
  const char* RCountedPtrType<moho::IFormationInstance>::GetName() const
  {
    static const fa::string sName =
      scfa::STR_Printf("CountedPtr<%s>", scfa::RTypeOf<moho::IFormationInstance>()->GetName());
    return sName.c_str();
  }

  fa::string RCountedPtrType<moho::IFormationInstance>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    auto* const slot = AsSlot(ref.mObj);
    if (!slot || !*slot) {
      return fa::string("NULL");
    }

    const scfa::RRef instanceRef = MakeIFormationInstanceRef(*slot);
    const fa::string inner = instanceRef.GetLexical();
    return scfa::STR_Printf("[%s]", inner.c_str());
  }

  const scfa::RIndexed* RCountedPtrType<moho::IFormationInstance>::IsIndexed() const
  {
    return static_cast<const scfa::RIndexed*>(this);
  }

  const scfa::RIndexed* RCountedPtrType<moho::IFormationInstance>::IsPointer() const
  {
    return static_cast<const scfa::RIndexed*>(this);
  }

  void RCountedPtrType<moho::IFormationInstance>::Init()
  {
    size_ = sizeof(moho::IFormationInstance*);
    version_ = 1;
    serLoadFunc_ = &SerLoad;
    serSaveFunc_ = &SerSave;
  }

  scfa::RRef RCountedPtrType<moho::IFormationInstance>::SubscriptIndex(
    void* obj,
    int ind
  ) const
  {
    (void)ind;
    auto* const slot = AsSlot(obj);
    return MakeIFormationInstanceRef(slot ? *slot : nullptr);
  }

  size_t RCountedPtrType<moho::IFormationInstance>::GetCount(
    void* obj
  ) const
  {
    auto* const slot = AsSlot(obj);
    return (slot && *slot) ? 1u : 0u;
  }

  /**
   * Reads the referenced instance, and when it differs from the one already in the slot, drops a reference on the
   * outgoing object and takes one on the incoming one.
   */
  void RCountedPtrType<moho::IFormationInstance>::SerLoad(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const slot = static_cast<moho::IFormationInstance**>(objectPtr);
    if (!slot) {
      return;
    }

    moho::IFormationInstance* const oldValue = *slot;
    moho::IFormationInstance* const newValue =
      ReadPointerWeakIFormationInstance(archive, ownerRef ? *ownerRef : scfa::RRef{});

    if (oldValue != newValue) {
      if (oldValue) {
        (void)oldValue->ReleaseReference();
      }

      *slot = newValue;
      if (newValue) {
        newValue->AddReference();
      }
    }
  }

  void RCountedPtrType<moho::IFormationInstance>::SerSave(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const slot = static_cast<moho::IFormationInstance**>(objectPtr);
    const scfa::RRef objectRef = MakeIFormationInstanceRef(slot ? *slot : nullptr);
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    scfa::WriteRawPointer(archive, objectRef, scfa::TrackedPointerState::Shared, owner);
  }

  void register_IFormationInstanceCountedPtrReflection()
  {
    (void)GetCountedPtrType();
  }
} // namespace moho

namespace
{
  struct IFormationInstanceCountedPtrReflectionBootstrap
  {
    IFormationInstanceCountedPtrReflectionBootstrap()
    {
      moho::register_IFormationInstanceCountedPtrReflection();
    }
  };

  IFormationInstanceCountedPtrReflectionBootstrap gIFormationInstanceCountedPtrReflectionBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  PreregisterIFormationInstancePointerType_096ddf,
  moho::PreregisterIFormationInstancePointerType
)
