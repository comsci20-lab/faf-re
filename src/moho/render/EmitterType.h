// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstdint>

namespace moho
{
  /**
   * Opaque emitter-kind enum consumed by EmitterType RTTI metadata.
   *
   * Notes:
   * Current FA evidence confirms enum width (`4`) and type name (`EmitterType`)
   * but does not expose lexical option labels in the RTTI init path.
   */
  enum EmitterType : std::int32_t;
} // namespace moho
