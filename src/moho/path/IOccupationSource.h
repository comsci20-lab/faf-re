// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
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
