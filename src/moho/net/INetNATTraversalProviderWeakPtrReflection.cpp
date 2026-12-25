// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/net/INetNATTraversalProviderWeakPtrReflection.h"

#include <cstdint>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Global.h"

namespace
{
  using WeakProviderPtr = std::weak_ptr<moho::INetNATTraversalProvider>;

  [[nodiscard]] scfa::RType* CachedProviderType()
  {
    return moho::INetNATTraversalProvider::StaticGetClass();
  }

  [[nodiscard]] scfa::RRef MakeWeakProviderRef(
    WeakProviderPtr* weakProvider
  )
  {
    scfa::RRef out{};
    out.mObj = weakProvider;
    out.mType = scfa::RTypeOf<WeakProviderPtr>();
    return out;
  }

  /**
   * Upcasts generic reflection reference to weak-pointer storage or throws on
   * type mismatch.
   */
  [[nodiscard]] WeakProviderPtr* TryUpcastWeakProviderOrThrow(
    const scfa::RRef& source
  )
  {
    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, scfa::RTypeOf<WeakProviderPtr>());
    if (!upcast.mObj) {
      throw std::bad_cast{};
    }
    return static_cast<WeakProviderPtr*>(upcast.mObj);
  }

  /**
   * Builds reflected object reference for NAT traversal provider pointer and
   * preserves most-derived complete-object pointer semantics.
   */
  [[nodiscard]] scfa::RRef MakeProviderRef(
    moho::INetNATTraversalProvider* provider
  )
  {
    scfa::RRef out{};
    out.mObj = nullptr;
    out.mType = CachedProviderType();
    if (!provider) {
      return out;
    }

    scfa::RType* dynamicType = CachedProviderType();
    try {
      dynamicType = scfa::LookupRType(typeid(*provider));
    } catch (...) {
      dynamicType = CachedProviderType();
    }

    std::int32_t baseOffset = 0;
    const bool isDerived = dynamicType->IsDerivedFrom(CachedProviderType(), &baseOffset);
    SCFA_ASSERT(isDerived);
    if (!isDerived) {
      out.mObj = provider;
      out.mType = dynamicType;
      return out;
    }

    out.mObj = scfa::CompleteObject(provider, baseOffset);
    out.mType = dynamicType;
    return out;
  }

  scfa::RRef NewWeakProviderRef()
  {
    return MakeWeakProviderRef(new WeakProviderPtr{});
  }

  scfa::RRef CopyWeakProviderRef(
    scfa::RRef* sourceRef
  )
  {
    auto* const weakProvider = new WeakProviderPtr{};
    if (sourceRef) {
      *weakProvider = *TryUpcastWeakProviderOrThrow(*sourceRef);
    }
    return MakeWeakProviderRef(weakProvider);
  }

  void DeleteWeakProvider(
    void* storage
  )
  {
    delete static_cast<WeakProviderPtr*>(storage);
  }

  scfa::RRef CtorWeakProviderRef(
    void* storage
  )
  {
    auto* const weakProvider = static_cast<WeakProviderPtr*>(storage);
    if (weakProvider) {
      new (weakProvider) WeakProviderPtr{};
    }
    return MakeWeakProviderRef(weakProvider);
  }

  scfa::RRef MoveWeakProviderRef(
    void* storage,
    scfa::RRef* sourceRef
  )
  {
    auto* const weakProvider = static_cast<WeakProviderPtr*>(storage);
    if (weakProvider) {
      new (weakProvider) WeakProviderPtr{};
      if (sourceRef) {
        *weakProvider = *TryUpcastWeakProviderOrThrow(*sourceRef);
      }
    }
    return MakeWeakProviderRef(weakProvider);
  }

  void DtrWeakProvider(
    void* storage
  )
  {
    auto* const weakProvider = static_cast<WeakProviderPtr*>(storage);
    if (weakProvider) {
      weakProvider->~WeakProviderPtr();
    }
  }

  scfa::RWeakPointerType<moho::INetNATTraversalProvider> gWeakProviderType;

  struct WeakProviderTypeRegistration
  {
    WeakProviderTypeRegistration()
    {
      scfa::PreRegisterRType(typeid(WeakProviderPtr), &gWeakProviderType);
    }
  };

  WeakProviderTypeRegistration gWeakProviderTypeRegistration;
} // namespace

scfa::RType* scfa::ResolveWeakPtrINetNATTraversalProviderType()
{
  return scfa::LookupRType(typeid(WeakProviderPtr));
}

/**
 * Builds one reflected `boost::weak_ptr<moho::INetNATTraversalProvider>` reference: stores the weak-pointer storage
 * address in `out->mObj` and the lazily-resolved cached `boost::weak_ptr<...>` `RType*` in `out->mType`.
 */
scfa::RRef* scfa::RRef_weak_ptr_INetNATTraversalProvider(
  scfa::RRef* const out,
  std::weak_ptr<moho::INetNATTraversalProvider>* const provider
)
{
  if (!out) {
    return nullptr;
  }
  *out = MakeWeakProviderRef(provider);
  return out;
}

scfa::RWeakPointerType<moho::INetNATTraversalProvider>::~RWeakPointerType() = default;

const char* scfa::RWeakPointerType<moho::INetNATTraversalProvider>::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("weak_ptr<%s>", CachedProviderType()->GetName());
  return sName.c_str();
}

fa::string scfa::RWeakPointerType<moho::INetNATTraversalProvider>::GetLexical(
  const scfa::RRef& ref
) const
{
  auto* const weakProvider = static_cast<const WeakProviderPtr*>(ref.mObj);
  if (!weakProvider) {
    return fa::string("NULL");
  }

  const std::shared_ptr<moho::INetNATTraversalProvider> locked = weakProvider->lock();
  if (!locked) {
    return fa::string("NULL");
  }

  const scfa::RRef providerRef = MakeProviderRef(locked.get());
  if (!providerRef.mObj) {
    return fa::string("NULL");
  }

  const fa::string inner = providerRef.GetLexical();
  return scfa::STR_Printf("[%s]", inner.c_str());
}

void scfa::RWeakPointerType<moho::INetNATTraversalProvider>::Init()
{
#if SCFA_ARCH_X86
  // Lua memory accounting charges this payload at this size on every build (LuaMemAccounting.cpp).
  static_assert(sizeof(std::weak_ptr<moho::INetNATTraversalProvider>) == 0x08);
#endif
  size_ = sizeof(std::weak_ptr<moho::INetNATTraversalProvider>);
  newRefFunc_ = &NewWeakProviderRef;
  cpyRefFunc_ = &CopyWeakProviderRef;
  deleteFunc_ = &DeleteWeakProvider;
  ctorRefFunc_ = &CtorWeakProviderRef;
  movRefFunc_ = &MoveWeakProviderRef;
  dtrFunc_ = &DtrWeakProvider;
}
