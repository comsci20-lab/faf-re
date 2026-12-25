// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/reflection/Reflection.h"
#include "moho/audio/AudioReflectionHelpers.h"

#include <typeinfo>

#include "moho/audio/CSimSoundManager.h"
#include "moho/audio/ISoundManager.h"
#include "moho/script/CScriptEvent.h"

namespace
{
  scfa::RType*& CachedISoundManagerType()
  {
    static scfa::RType* sType = nullptr;
    return sType;
  }

  scfa::RType*& CachedCScriptEventType()
  {
    static scfa::RType* sType = nullptr;
    return sType;
  }

} // namespace

namespace moho::audio_reflection
{
  scfa::RType* ResolveISoundManagerType()
  {
    return scfa::CachedLookup(CachedISoundManagerType(), typeid(moho::ISoundManager));
  }

  scfa::RType* ResolveCScriptEventType()
  {
    return scfa::CachedLookup(CachedCScriptEventType(), typeid(moho::CScriptEvent));
  }

  void AddBase(
    scfa::RType* const ownerType,
    scfa::RType* const baseType
  )
  {
    if (!ownerType || !baseType) {
      return;
    }

    scfa::AddReflectedBaseType(ownerType, baseType);
  }

} // namespace moho::audio_reflection
