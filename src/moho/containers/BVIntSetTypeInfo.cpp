// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/containers/BVIntSetTypeInfo.h"

#include <typeinfo>

#include "moho/containers/BVIntSet.h"

namespace moho
{
  /**
   * Constructs the descriptor and preregisters it for `BVIntSet` RTTI lookup.
   */
  BVIntSetTypeInfo::BVIntSetTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(BVIntSet), this);
  }

  BVIntSetTypeInfo::~BVIntSetTypeInfo() = default;

  const char* BVIntSetTypeInfo::GetName() const
  {
    return "BVIntSet";
  }

  /**
   * Sets BVIntSet size metadata and finalizes reflection setup.
   */
  void BVIntSetTypeInfo::Init()
  {
    size_ = sizeof(BVIntSet);
    scfa::RType::Init();
    Finish();
  }
} // namespace moho
