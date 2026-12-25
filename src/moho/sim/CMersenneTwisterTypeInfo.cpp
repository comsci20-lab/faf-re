// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/CMersenneTwisterTypeInfo.h"

#include <typeinfo>

#include "moho/sim/CMersenneTwister.h"

namespace moho
{
  CMersenneTwisterTypeInfo::CMersenneTwisterTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CMersenneTwister), this);
  }

  CMersenneTwisterTypeInfo::~CMersenneTwisterTypeInfo() = default;

  const char* CMersenneTwisterTypeInfo::GetName() const
  {
    return "CMersenneTwister";
  }

  void CMersenneTwisterTypeInfo::Init()
  {
    size_ = sizeof(CMersenneTwister);
    scfa::RType::Init();
    Finish();
  }
} // namespace moho
