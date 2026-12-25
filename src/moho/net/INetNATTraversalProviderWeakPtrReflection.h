// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>
#include "scfa/core/reflection/Reflection.h"
#include "moho/net/INetNATTraversalProvider.h"

namespace scfa
{
  template <class T>
  class RWeakPointerType;

  /**
   * Reflection adapter for `boost::weak_ptr<moho::INetNATTraversalProvider>`.
   */
  template <>
  class RWeakPointerType<moho::INetNATTraversalProvider> final : public scfa::RType
  {
  public:
    ~RWeakPointerType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    void Init() override;
  };

  [[nodiscard]] RType* ResolveWeakPtrINetNATTraversalProviderType();

  /**
   * Builds one reflected `boost::weak_ptr<moho::INetNATTraversalProvider>` reference by storing the weak-pointer
   * storage address in `out->mObj` and the cached `boost::weak_ptr<...>` `RType*` in `out->mType`.
   */
  RRef* RRef_weak_ptr_INetNATTraversalProvider(RRef* out, std::weak_ptr<moho::INetNATTraversalProvider>* provider);
} // namespace scfa
