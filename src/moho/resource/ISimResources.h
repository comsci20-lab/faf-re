// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/utils/SharedPtrUtils.h"
#include <type_traits>

#include "IResources.h"

namespace scfa
{
  class RType;
}

namespace moho
{
  class ISimResources;
  class CSimResources;

  class ISimResources : public IResources
  {
  public:
    static scfa::RType* sType;

  protected:
    /**
     * Initializes one `ISimResources` interface subobject vtable lane.
     */
    ISimResources();
    ~ISimResources() override = default;
  };

  namespace detail
  {

  } // namespace detail

  static_assert(std::is_polymorphic<ISimResources>::value, "ISimResources must remain polymorphic");
  static_assert(std::is_abstract<ISimResources>::value, "ISimResources must remain abstract");
} // namespace moho
