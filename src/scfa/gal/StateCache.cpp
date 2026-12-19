// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "StateCache.h"

#include "scfa/gal/D3D9Utils.h"

namespace scfa::gal
{
  // The three caches `StateManagerD3D9` holds, emitted here once each.
  template class StateCache<_D3DRENDERSTATETYPE, unsigned int>;
  template class StateCache<_D3DSAMPLERSTATETYPE, unsigned int>;
  template class StateCache<_D3DTEXTURESTAGESTATETYPE, unsigned int>;

  // vtable + map.
} // namespace scfa::gal
