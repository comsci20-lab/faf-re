// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/RResId.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/misc/StartupHelpers.h"

namespace
{
  using TypeInfo = moho::RResIdType;

  [[nodiscard]] TypeInfo& AcquireRResIdType()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  void register_RResIdType_00BC5A60_Impl()
  {
    (void)AcquireRResIdType();
  }

  struct RResIdTypeBootstrap
  {
    RResIdTypeBootstrap()
    {
      (void)register_RResIdType_00BC5A60_Impl();
    }
  };

  RResIdTypeBootstrap gRResIdTypeBootstrap;
} // namespace

namespace moho
{
  scfa::RType* RResId::sType = nullptr;

  scfa::RType* RResId::StaticGetClass()
  {
    if (sType == nullptr) {
      sType = scfa::LookupRType(typeid(RResId));
    }
    return sType;
  }

  fa::string RES_CompletePath(
    const scfa::StrArg resourceName,
    const scfa::StrArg sourceName
  )
  {
    const fa::string sourceDir = FILE_DirPrefix(sourceName);
    const fa::string absolutePath = FILE_MakeAbsolute(resourceName, sourceDir.c_str());
    return FILE_CollapsePath(absolutePath.c_str(), nullptr);
  }

  RResIdType::RResIdType()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RResId), this);
    RResId::sType = this;
  }

  RResIdType::~RResIdType() = default;

  const char* RResIdType::GetName() const
  {
    return "RResId";
  }

  fa::string RResIdType::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const auto* const resourceId = static_cast<const RResId*>(ref.mObj);
    if (resourceId == nullptr) {
      return {};
    }
    return resourceId->name;
  }

  bool RResIdType::SetLexical(
    const scfa::RRef& ref,
    const char* const lexical
  ) const
  {
    auto* const resourceId = static_cast<RResId*>(ref.mObj);
    if (resourceId == nullptr) {
      return false;
    }

    resourceId->name.assign_owned(lexical != nullptr ? lexical : "");
    scfa::STR_NormalizeFilenameLowerSlash(resourceId->name);
    return true;
  }

  void RResIdType::Init()
  {
    size_ = sizeof(RResId);
    scfa::RType::Init();
    Finish();
  }
} // namespace moho
