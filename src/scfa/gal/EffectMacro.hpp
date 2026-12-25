// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "legacy/containers/String.h"

namespace scfa::gal
{
  class EffectMacro
  {
  public:
    EffectMacro() = default;

    /**
     * Copy-constructs one effect-macro entry by assigning both key/value
     * text lanes from source.
     */
    EffectMacro(const EffectMacro& other);

    /**
     * Constructs one effect-macro entry from raw C-string key/value pairs.
     */
    EffectMacro(const char* keyText, const char* valueText);

    /**
     * Owns the scalar-deleting destructor thunk for effect macro entries.
     */
    virtual ~EffectMacro();

  public:
    fa::string keyText_;
    fa::string valueText_;
  };
} // namespace scfa::gal
