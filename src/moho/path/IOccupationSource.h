// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

namespace moho
{
  struct SNamedFootprint;
  class COGrid;
} // namespace moho

namespace moho
{
  class IOccupationSource
  {
  public:
    void* v0;
    COGrid* grid;
    SNamedFootprint* footprint;
  };
} // namespace moho
