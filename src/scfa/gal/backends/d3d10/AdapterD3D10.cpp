// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d10/D3D10Private.h"

namespace scfa::gal
{
  namespace
  {

    constexpr DXGI_FORMAT kAdapterProbeFormats[8] = {
      static_cast<DXGI_FORMAT>(10),
      static_cast<DXGI_FORMAT>(24),
      static_cast<DXGI_FORMAT>(28),
      static_cast<DXGI_FORMAT>(29),
      static_cast<DXGI_FORMAT>(85),
      static_cast<DXGI_FORMAT>(86),
      static_cast<DXGI_FORMAT>(87),
      static_cast<DXGI_FORMAT>(88),
    };

    /**
     * Initializes one adapter-mode entry from `(format, output)`, resets its
     * embedded mode-vector lanes, and snapshots one output descriptor.
     */
    AdapterModeD3D10* InitializeAdapterModeEntry(
      AdapterModeD3D10* const entry,
      const std::uint32_t format,
      IDXGIOutput* const output
    )
    {
      entry->format_ = format;
      entry->output_ = output;
      entry->modes_.clear();
      entry->outputDesc_ = {};
      if (output != nullptr) {
        static_cast<void>(output->GetDesc(&entry->outputDesc_));
      }
      return entry;
    }
  } // namespace

  /**
   * Initializes one adapter wrapper from one DXGI adapter pointer and captures
   * the adapter descriptor payload.
   */
  AdapterD3D10::AdapterD3D10(
    IDXGIAdapter* const dxgiAdapter
  )
    : dxgiAdapter_(dxgiAdapter)
    , description_()
    , modes_()
  {
    if (dxgiAdapter_ != nullptr) {
      static_cast<void>(dxgiAdapter_->GetDesc(&description_));
    }
  }

  /**
   * Copy-constructs one adapter wrapper by cloning descriptor payload and
   * deep-copying cached mode vectors from `other`.
   */
  AdapterD3D10::AdapterD3D10(
    const AdapterD3D10& other
  )
    : dxgiAdapter_(other.dxgiAdapter_)
    , description_(other.description_)
    , modes_(other.modes_)
  {}

  /**
   * Copy-assigns adapter pointer/descriptor lanes and deep-copies the cached
   * mode-vector lane from `other`.
   */
  AdapterD3D10& AdapterD3D10::operator=(
    const AdapterD3D10& other
  )
  {
    dxgiAdapter_ = other.dxgiAdapter_;
    description_ = other.description_;
    modes_ = other.modes_;
    return *this;
  }

  /**
   * Enumerates outputs and cached display-mode lists for the DXGI format probe
   * set into the local mode cache.
   */
  int AdapterD3D10::ProbeOutputsAndModes()
  {
    IDXGIOutput* output = nullptr;
    const HRESULT result = dxgiAdapter_->EnumOutputs(0U, &output);
    if (result == DXGI_ERROR_NOT_FOUND) {
      return 0;
    }

    if (result >= 0) {
      // One entry per probe, built before the format loop and appended once
      // after it. `format_` is left at zero here; the entry describes the
      // *output*, and every format's modes accumulate into its single `modes_`
      // lane.
      AdapterModeD3D10 modeEntry{};
      static_cast<void>(InitializeAdapterModeEntry(&modeEntry, 0U, output));

      for (const DXGI_FORMAT format : kAdapterProbeFormats) {
        UINT modeCount = 0U;
        if (output->GetDisplayModeList(format, 0U, &modeCount, nullptr) == DXGI_ERROR_NOT_FOUND) {
          break;
        }

        // The scratch buffer is allocated unconditionally on the count result
        // (including the `modeCount == 0` case) and released before the next
        // format probe; only the second GetDisplayModeList's HRESULT gates the
        // append loop.
        auto* const scratch =
          static_cast<DXGI_MODE_DESC*>(::operator new(static_cast<std::size_t>(modeCount) * sizeof(DXGI_MODE_DESC)));
        if (output->GetDisplayModeList(format, 0U, &modeCount, scratch) >= 0) {
          for (UINT modeIndex = 0U; modeIndex < modeCount; ++modeIndex) {
            modeEntry.modes_.push_back(scratch[modeIndex]);
          }
        }
        ::operator delete(scratch); // allocated with ::operator new above
      }

      modes_.push_back(modeEntry);
    }

    return result;
  }

  /**
   * Owns the scalar-deleting destructor path for adapter wrappers and tears down retained adapter-mode heap storage.
   * Like the plain destructor it releases no COM pointer: copies share the adapter and output pointers without AddRef.
   */
  AdapterD3D10::~AdapterD3D10()
  {
    // Each entry's inner mode vector goes with the outer one; both are real
    // containers, so `modes_ = {}` is the whole teardown.
    modes_ = fa::vector<AdapterModeD3D10>{};
  }
} // namespace scfa::gal
