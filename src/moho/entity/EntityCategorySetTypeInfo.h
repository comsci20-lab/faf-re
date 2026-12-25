// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/String.h"
#include "moho/entity/EntityCategoryReflection.h"

namespace moho
{
  struct RBlueprint;

  template <class T, class U>
  class BVSetRType;

  /**
   * `EntityCategoryTypeInfo` derives from this and is the type actually
   * registered for `EntityCategorySet`. This half supplies the composed type
   * name and the size/version/serializer half of Init; the derived half adds
   * the reference-lifecycle callbacks and finishes registration.
   */
  template <>
  class BVSetRType<const RBlueprint*, EntityCategoryHelper> : public scfa::RType
  {
  public:
    ~BVSetRType() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };
} // namespace moho
