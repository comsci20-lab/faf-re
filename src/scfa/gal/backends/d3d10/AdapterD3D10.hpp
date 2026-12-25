// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <dxgi.h>

#include "legacy/containers/Vector.h"

namespace scfa::gal
{
  struct AdapterModeD3D10
  {
    std::uint32_t format_ = 0U; // DXGI_FORMAT
    IDXGIOutput* output_ = nullptr;
    DXGI_OUTPUT_DESC outputDesc_{};
    fa::vector<DXGI_MODE_DESC> modes_{};
  };


  class AdapterD3D10
  {
  public:
    /**
     * Initializes one adapter wrapper from one DXGI adapter pointer and
     * captures the adapter descriptor payload.
     */
    explicit AdapterD3D10(IDXGIAdapter* dxgiAdapter);

    /**
     * Copy-constructs one adapter wrapper by cloning descriptor payload and
     * deep-copying cached mode vectors from `other`.
     */
    AdapterD3D10(const AdapterD3D10& other);

    /**
     * Copy-assigns adapter pointer/descriptor lanes and deep-copies the
     * cached mode-vector lane from `other`.
     */
    AdapterD3D10& operator=(const AdapterD3D10& other);

    /**
     * Enumerates outputs and cached display-mode lists for the DXGI format
     * probe set into the local mode cache.
     */
    int ProbeOutputsAndModes();

    /**
     * Owns the scalar-deleting destructor thunk and releases retained
     * adapter-mode heap storage.
     */
    virtual ~AdapterD3D10();

  public:
    IDXGIAdapter* dxgiAdapter_ = nullptr;
    DXGI_ADAPTER_DESC description_{};
    fa::vector<AdapterModeD3D10> modes_{};
  };
} // namespace scfa::gal
