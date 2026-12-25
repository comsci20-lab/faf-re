// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class STIMap;

  /**
   * Constructs/preregisters RTTI metadata for `STIMap`.
   */
  [[nodiscard]] scfa::RType* preregister_STIMapTypeInfo();
} // namespace moho

namespace scfa
{
  /**
   * Builds one typed reflection reference for a `STIMap*` pointer.
   */
  scfa::RRef* RRef_STIMap(scfa::RRef* outRef, moho::STIMap* value);

  /**
   * Reads one tracked-pointer lane, upcasts it to `STIMap`, and raises
   * `SerializationError` on mismatched pointee type.
   */
  [[nodiscard]] moho::STIMap* ReadPointerSTIMap(scfa::ReadArchive* archive, const scfa::RRef& ownerRef);

  /**
   * Writes one `STIMap*` as an unowned tracked-pointer lane owned by
   * `ownerRef`.
   */
  scfa::WriteArchive*
  WriteUnownedPointerSTIMap(moho::STIMap* value, scfa::WriteArchive* archive, const scfa::RRef& ownerRef);

} // namespace scfa
