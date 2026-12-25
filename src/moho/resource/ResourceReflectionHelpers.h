// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho::resource_reflection
{
  [[nodiscard]] scfa::RType* ResolveCAniSkelType();
  [[nodiscard]] scfa::RType* ResolveCParticleTextureType();
  [[nodiscard]] scfa::RType* ResolveCSimResourcesType();
  [[nodiscard]] scfa::RType* ResolveISimResourcesType();
  [[nodiscard]] scfa::RType* ResolveIResourcesType();
  /**
   * Returns cached `RD3DTextureResource` reflected type, resolving it lazily.
   */
  [[nodiscard]] scfa::RType* ResolveRD3DTextureResourceType();
  /**
   * Returns cached `ID3DTextureSheet` reflected type, resolving it lazily.
   */
  [[nodiscard]] scfa::RType* ResolveID3DTextureSheetType();

  void AddBase(scfa::RType* ownerType, scfa::RType* baseType);

} // namespace moho::resource_reflection
