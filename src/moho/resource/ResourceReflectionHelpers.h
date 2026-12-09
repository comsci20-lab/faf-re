// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "gpg/core/reflection/Reflection.h"

namespace moho::resource_reflection
{
  [[nodiscard]] gpg::RType* ResolveCAniSkelType();
  [[nodiscard]] gpg::RType* ResolveCParticleTextureType();
  [[nodiscard]] gpg::RType* ResolveCSimResourcesType();
  [[nodiscard]] gpg::RType* ResolveISimResourcesType();
  [[nodiscard]] gpg::RType* ResolveIResourcesType();
  /**
   * Address: 0x004441C0 (FUN_004441C0)
   *
   * What it does:
   * Returns cached `RD3DTextureResource` reflected type, resolving it lazily.
   */
  [[nodiscard]] gpg::RType* ResolveRD3DTextureResourceType();
  /**
   * Address: 0x00444200 (FUN_00444200)
   *
   * What it does:
   * Returns cached `ID3DTextureSheet` reflected type, resolving it lazily.
   */
  [[nodiscard]] gpg::RType* ResolveID3DTextureSheetType();

  void AddBase(gpg::RType* ownerType, gpg::RType* baseType);

} // namespace moho::resource_reflection
