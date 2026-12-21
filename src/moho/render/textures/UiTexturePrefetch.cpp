// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/render/textures/UiTexturePrefetch.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>
#include <typeinfo>
#include <unordered_set>
#include <utility>
#include <vector>

#include "moho/console/CConCommand.h"
#include "moho/core/CpuBudget.h"
#include "moho/render/textures/SBatchTextureData.h"
#include "moho/resource/ResourceManager.h"
#include "moho/serialization/PrefetchHandleBase.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/LocalCache.h"
#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/GpuDriven.h"

namespace moho
{
  bool ui_TexturePrefetch = true;

  TConVar<bool> gTConVar_ui_TexturePrefetch(
    "ui_TexturePrefetch",
    "Interface: 1 (default) reads and decodes the images the battle interface loaded in the last games while the "
    "next game loads (Direct3D 11 and 12 and Vulkan, with 4 or more CPUs); 0 leaves them to the main thread as the "
    "interface asks for them.",
    &ui_TexturePrefetch
  );

  namespace
  {
    using ImageList = ui_texture_prefetch::ImageList;

    struct PrefetchState
    {
      std::mutex lock;
      std::vector<PrefetchHandleBase> handles; // what the prefetch worker was given for this game
      std::unordered_set<std::string> queued;  // their paths
      std::vector<std::string> recorded;       // this game's images, in the order it loaded them
      std::unordered_set<std::string> recordedSet;
      std::size_t prefetchedHits = 0U; // recorded images that had been queued
      bool recording = false;
      std::atomic<bool> recordingFlag{false}; // `recording`, read without the lock once a frame
      std::chrono::steady_clock::time_point since;
    };

    /** Never freed: the prefetch handles must not outlive the resource manager at exit. */
    PrefetchState& State()
    {
      static PrefetchState* const state = new PrefetchState();
      return *state;
    }

    [[nodiscard]] std::string ListPath()
    {
      const std::string& directory = scfa::LocalCacheDirectory();
      return directory.empty() ? std::string() : directory + "ui-textures.txt";
    }

    [[nodiscard]] std::string Lowered(
      const std::string_view path
    )
    {
      std::string lowered(path);
      std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](const char c) {
        return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
      });
      return lowered;
    }

    [[nodiscard]] ImageList ReadList(
      const std::string& path
    )
    {
      std::ifstream file(path, std::ios::binary);
      const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
      return ui_texture_prefetch::ParseList(text);
    }

    /** Written whole and then renamed, so a reader never sees half a list. */
    void WriteList(
      const std::string& path,
      const std::vector<std::string>& recorded
    )
    {
      const std::string text = ui_texture_prefetch::NextList(ReadList(path), recorded, ui_texture_prefetch::kListLimit);
      const std::string temporary = path + ".tmp";
      {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        file << text;
        if (!file) {
          return;
        }
      }
      std::error_code error;
      std::filesystem::rename(temporary, path, error);
    }

    [[nodiscard]] const scfa::RType* ImageType()
    {
      if (SBatchTextureData::sType == nullptr) {
        SBatchTextureData::sType = scfa::LookupRType(typeid(SBatchTextureData));
      }
      return SBatchTextureData::sType;
    }

    /** Ends this game's recording: hands the list to a writer thread and lets go of the prefetched images. */
    void Finish()
    {
      PrefetchState& state = State();
      std::vector<PrefetchHandleBase> released;
      std::vector<std::string> recorded;
      std::size_t queued = 0U;
      std::size_t hits = 0U;
      bool wasRecording = false;
      {
        const std::lock_guard<std::mutex> guard(state.lock);
        wasRecording = state.recording;
        state.recording = false;
        state.recordingFlag.store(false, std::memory_order_relaxed);
        recorded.swap(state.recorded);
        state.recordedSet.clear();
        released.swap(state.handles);
        queued = state.queued.size();
        state.queued.clear();
        hits = std::exchange(state.prefetchedHits, 0U);
      }
      if (wasRecording && !recorded.empty()) {
        scfa::Logf(
          "ui_TexturePrefetch: the interface loaded %zu images in its first %d s, %zu of them prefetched (%zu queued)",
          recorded.size(),
          ui_texture_prefetch::kRecordSeconds,
          hits,
          queued
        );
        if (std::string path = ListPath(); !path.empty()) {
          std::thread([path = std::move(path), recorded = std::move(recorded)] {
            WriteList(path, recorded);
          }).detach();
        }
      }
      released.clear(); // images nobody asked for are freed here
    }
  } // namespace

  namespace ui_texture_prefetch
  {
    void OnLoadingStarted()
    {
      Finish(); // a game that never built or destroyed its interface
      scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
      if (
        !ui_TexturePrefetch || device == nullptr ||
        (device->GetGpuDrivenFeatures() & scfa::gal::kGpuFeatureThreadedImageDecode) == 0U ||
        UsableProcessCpus() < kMinCpus
      ) {
        return;
      }
      const std::string path = ListPath();
      if (path.empty()) {
        return;
      }
      const ImageList list = ReadList(path);
      if (list.empty()) {
        return;
      }
      ResourceManager* const manager = RES_GetResourceManager();
      const scfa::RType* const type = ImageType();
      std::vector<PrefetchHandleBase> handles;
      std::unordered_set<std::string> queued;
      handles.reserve(list.size());
      for (const auto& [image, games] : list) {
        handles.push_back(manager->PrefetchResourceSoon(image.c_str(), type));
        queued.insert(image);
      }
      PrefetchState& state = State();
      {
        const std::lock_guard<std::mutex> guard(state.lock);
        state.handles = std::move(handles);
        state.queued = std::move(queued);
      }
      scfa::Logf("ui_TexturePrefetch: %zu interface images queued from the last games' list", list.size());
    }

    void OnInterfaceCreating()
    {
      PrefetchState& state = State();
      std::vector<PrefetchHandleBase> handles;
      {
        const std::lock_guard<std::mutex> guard(state.lock);
        state.recording = true;
        state.recordingFlag.store(true, std::memory_order_relaxed);
        state.since = std::chrono::steady_clock::now();
        state.recorded.clear();
        state.recordedSet.clear();
        state.prefetchedHits = 0U;
        handles = state.handles;
      }
      if (!handles.empty()) { // outside the lock above: IsPrefetched takes the resource manager's
        ResourceManager* const manager = RES_GetResourceManager();
        const auto ready = std::count_if(handles.begin(), handles.end(), [manager](const PrefetchHandleBase& handle) {
          return manager->IsPrefetched(handle);
        });
        scfa::Logf(
          "ui_TexturePrefetch: %zu of %zu queued images ready as the interface is built",
          static_cast<std::size_t>(ready),
          handles.size()
        );
      }
    }

    void OnImageLoaded(
      const std::string_view path
    )
    {
      PrefetchState& state = State();
      bool expired = false;
      {
        const std::lock_guard<std::mutex> guard(state.lock);
        if (!state.recording || path.empty() || path.front() != '/') {
          return;
        }
        expired = std::chrono::steady_clock::now() - state.since > std::chrono::seconds(kRecordSeconds);
        if (!expired) {
          std::string image = Lowered(path);
          if (state.recordedSet.insert(image).second) {
            state.prefetchedHits += state.queued.contains(image) ? 1U : 0U;
            state.recorded.push_back(std::move(image));
          }
        }
      }
      if (expired) {
        Finish();
      }
    }

    void OnFrame()
    {
      PrefetchState& state = State();
      if (!state.recordingFlag.load(std::memory_order_relaxed)) {
        return;
      }
      bool expired = false;
      {
        const std::lock_guard<std::mutex> guard(state.lock);
        expired =
          state.recording && std::chrono::steady_clock::now() - state.since > std::chrono::seconds(kRecordSeconds);
      }
      if (expired) {
        Finish();
      }
    }

    void OnInterfaceDestroyed()
    {
      Finish();
    }
  } // namespace ui_texture_prefetch
} // namespace moho
