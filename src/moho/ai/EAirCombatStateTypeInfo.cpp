// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/EAirCombatStateTypeInfo.h"

#include "moho/ai/EAirCombatState.h"

using namespace moho;

EAirCombatStateTypeInfo::~EAirCombatStateTypeInfo() = default;

/**
 * Returns the reflection type name literal for EAirCombatState.
 */
const char* EAirCombatStateTypeInfo::GetName() const
{
  return "EAirCombatState";
}

/**
 * Writes enum width and finalizes metadata.
 */
void EAirCombatStateTypeInfo::Init()
{
  size_ = sizeof(EAirCombatState);
  scfa::RType::Init();
  Finish();
}
