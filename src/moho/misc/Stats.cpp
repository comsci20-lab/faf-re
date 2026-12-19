// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "Stats.h"
using namespace moho;

// Provide an out-of-class definition for the pure virtual to act as key function.
template <class TItem>
void Stats<TItem>::Delete(
  const char* /*statPath*/
)
{
  /* no body needed */
}
