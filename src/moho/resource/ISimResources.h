// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "gpg/core/utils/SharedPtrUtils.h"
#include <type_traits>

#include "IResources.h"

namespace gpg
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
    static gpg::RType* sType;

  protected:
    /**
     * Address: 0x00546E70 (FUN_00546E70)
     *
     * What it does:
     * Initializes one `ISimResources` interface subobject vtable lane.
     */
    ISimResources();
    ~ISimResources() override = default;
  };

  namespace detail
  {

  } // namespace detail

  SCFA_LAYOUT_ASSERT(sizeof(ISimResources) == 0x4, "ISimResources size must be 0x4");
  static_assert(std::is_polymorphic<ISimResources>::value, "ISimResources must remain polymorphic");
  static_assert(std::is_abstract<ISimResources>::value, "ISimResources must remain abstract");
} // namespace moho
