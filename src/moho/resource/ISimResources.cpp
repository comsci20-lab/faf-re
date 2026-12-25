// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ISimResources.h"
#include "CSimResources.h"

namespace moho
{
  scfa::RType* ISimResources::sType = nullptr;

  /**
   * `CSimResources` objects are owned by `boost::shared_ptr<CSimResources>` (`Sim::mSimResources`); their
   * `sp_enable_shared_from_this` step does nothing.
   */
  ISimResources::ISimResources() = default;
} // namespace moho

namespace moho::detail
{

} // namespace moho::detail
