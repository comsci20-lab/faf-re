// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/console/CConAlias.h"
#include "moho/sim/CSimConFunc.h"
#include "moho/sim/Sim.h"

namespace moho
{
  moho::CConAlias gConAlias_sim_Gravity(
    "sim_Gravity",
    "Show or change the current gravity.  Units are ogrids/(second^2)",
    "DoSimCommand sim_Gravity"
  );

  CSimConFunc gSimConFunc_sim_Gravity(false, "sim_Gravity", &Sim::sim_Gravity);

} // namespace moho
