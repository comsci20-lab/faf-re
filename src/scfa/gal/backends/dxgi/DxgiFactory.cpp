// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "DxgiFactory.h"

#include <Windows.h>

#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/backends/common/AdapterPick.h"

namespace scfa::gal::dxgi
{
  using Microsoft::WRL::ComPtr;

  std::string AdapterInfo::Name() const
  {
    char utf8[256]{};
    const int written =
      ::WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, utf8, static_cast<int>(sizeof(utf8)), nullptr, nullptr);
    return (written > 0) ? std::string(utf8) : std::string("unknown adapter");
  }

  std::uint32_t AdapterInfo::RefreshHz(
    const DXGI_MODE_DESC& mode
  ) noexcept
  {
    const DXGI_RATIONAL& rate = mode.RefreshRate;
    if (rate.Denominator == 0U) {
      return rate.Numerator;
    }
    // Round, so 59.94 Hz lists as 60 the way D3D9 reports it.
    return (rate.Numerator + rate.Denominator / 2U) / rate.Denominator;
  }

  HRESULT Factory::Create()
  {
    Release();

    HRESULT result = ::CreateDXGIFactory1(IID_PPV_ARGS(&mFactory));
    if (FAILED(result)) {
      return result;
    }

    // DXGI 1.2 brought CreateSwapChainForHwnd and the flip model.
    static_cast<void>(mFactory.As(&mFactory2));

    // DXGI 1.4 (Windows 10) brought FLIP_DISCARD; IDXGIFactory4 is the marker.
    ComPtr<IDXGIFactory4> factory4;
    mSupportsFlipDiscard = SUCCEEDED(mFactory.As(&factory4));

    ComPtr<IDXGIFactory5> factory5;
    if (SUCCEEDED(mFactory.As(&factory5))) {
      BOOL allowTearing = FALSE;
      if (
        SUCCEEDED(
          factory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing, sizeof(allowTearing))
        )
      ) {
        mSupportsTearing = (allowTearing != FALSE);
      }
    }

    return S_OK;
  }

  void Factory::EnumerateAdapters(
    const DXGI_FORMAT modeFormat
  )
  {
    mAdapters.clear();
    mModeFormat = modeFormat;
    if (mFactory == nullptr) {
      return;
    }

    std::vector<AdapterInfo> software;
    for (UINT adapterIndex = 0U;; ++adapterIndex) {
      AdapterInfo info{};
      const HRESULT adapterResult = mFactory->EnumAdapters1(adapterIndex, &info.adapter);
      if (FAILED(adapterResult)) {
        if (adapterResult != DXGI_ERROR_NOT_FOUND) {
          scfa::Warnf(
            "dxgi: EnumAdapters1(%u) failed (HRESULT 0x%08lX)", adapterIndex, static_cast<unsigned long>(adapterResult)
          );
        }
        break;
      }
      static_cast<void>(info.adapter->GetDesc1(&info.desc));

      for (UINT outputIndex = 0U;; ++outputIndex) {
        OutputInfo output{};
        // Not only NOT_FOUND ends the list: a session with no display fails with another error and no output.
        const HRESULT outputResult = info.adapter->EnumOutputs(outputIndex, &output.output);
        if (FAILED(outputResult)) {
          if (outputResult != DXGI_ERROR_NOT_FOUND) {
            scfa::Warnf(
              "dxgi: EnumOutputs(%u) failed (HRESULT 0x%08lX)", outputIndex, static_cast<unsigned long>(outputResult)
            );
          }
          break;
        }
        static_cast<void>(output.output->GetDesc(&output.desc));

        UINT modeCount = 0U;
        if (SUCCEEDED(output.output->GetDisplayModeList(modeFormat, 0U, &modeCount, nullptr)) && modeCount != 0U) {
          output.modes.resize(modeCount);
          if (FAILED(output.output->GetDisplayModeList(modeFormat, 0U, &modeCount, output.modes.data()))) {
            modeCount = 0U;
          }
          output.modes.resize(modeCount);
        }
        info.outputs.push_back(std::move(output));
      }

      if (info.IsSoftware()) {
        software.push_back(std::move(info));
      } else {
        mAdapters.push_back(std::move(info));
      }
    }

    if (mAdapters.empty()) {
      mAdapters = std::move(software);
    }
  }

  int Factory::HighPerformanceIndex() const
  {
    ComPtr<IDXGIFactory6> factory6;
    if (mAdapters.size() < 2U || FAILED(mFactory.As(&factory6))) {
      return -1;
    }

    ComPtr<IDXGIAdapter1> preferred;
    DXGI_ADAPTER_DESC1 desc{};
    if (
      FAILED(
        factory6->EnumAdapterByGpuPreference(0U, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&preferred))
      ) ||
      FAILED(preferred->GetDesc1(&desc))
    ) {
      return -1;
    }

    // Keep EnumAdapters1 order for /adapter. Two cards can have the same name, but each has its own LUID.
    for (std::size_t i = 0; i < mAdapters.size(); ++i) {
      const LUID& id = mAdapters[i].desc.AdapterLuid;
      if (id.LowPart == desc.AdapterLuid.LowPart && id.HighPart == desc.AdapterLuid.HighPart) {
        return static_cast<int>(i);
      }
    }
    return -1;
  }

  std::uint32_t Factory::ChooseAdapter(
    const std::int32_t contextAdapter
  ) const
  {
    std::vector<AdapterCandidate> candidates;
    for (const AdapterInfo& adapter : mAdapters) {
      candidates.push_back(AdapterCandidate{adapter.Name(), false, true});
    }
    const AdapterChoice& choice = GetAdapterChoice();
    const int highPerformance = HighPerformanceIndex();
    // Named in the log, so a report from a laptop with two GPUs shows what Automatic was offered.
    if (highPerformance >= 0) {
      scfa::Logf(
        "dxgi: DXGI's high-performance adapter is %d '%s'",
        highPerformance,
        mAdapters[static_cast<std::size_t>(highPerformance)].Name().c_str()
      );
    }
    const AdapterPick pick =
      PickAdapter(candidates, choice.byIndex, contextAdapter, choice.name, false, highPerformance);
    if (pick.nameMissing) {
      scfa::Warnf("dxgi: the chosen graphics card '%s' is not here, using Automatic", choice.name.c_str());
    }
    return pick.index >= 0 ? static_cast<std::uint32_t>(pick.index) : 0U;
  }

  void Factory::GetAdapterNames(
    std::vector<std::string>& outNames
  ) const
  {
    outNames.clear();
    for (const AdapterInfo& adapter : mAdapters) {
      if (!adapter.IsSoftware()) {
        outNames.push_back(adapter.Name());
      }
    }
  }

  void Factory::Release() noexcept
  {
    mAdapters.clear();
    mFactory2.Reset();
    mFactory.Reset();
    mSupportsFlipDiscard = false;
    mSupportsTearing = false;
  }
} // namespace scfa::gal::dxgi
