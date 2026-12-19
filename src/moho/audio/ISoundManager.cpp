// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "ISoundManager.h"
#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  ISoundManager::ISoundManager() = default;

  ISoundManager::~ISoundManager() = default;
} // namespace moho

namespace moho
{
  struct ISoundManagerSerializer : scfa::SerSaveLoadHelper<ISoundManager>
  {};
} // namespace moho

namespace
{
  moho::ISoundManagerSerializer gISoundManagerSerializer;
} // namespace
