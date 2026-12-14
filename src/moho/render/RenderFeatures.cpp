// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/render/RenderFeatures.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "gpg/core/utils/Logging.h"
#include "gpg/gal/Device.hpp"
#include "gpg/gal/GpuDriven.h"
#include "lua/LuaObject.h"
#include "moho/console/CConCommand.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/misc/StartupHelpers.h"
#include "moho/render/VisualPreset.h"
#include "platform/Power.h"

namespace moho::render
{
  namespace
  {
    std::vector<Feature>& Registry()
    {
      static std::vector<Feature> registry;
      return registry;
    }

    Api gActive = Api::D3D11;
    bool gActiveKnown = false;

    int LimitLevel(
      const Feature& feature,
      const Api api,
      int level
    )
    {
      const int top = static_cast<int>(feature.states.size()) - 1;
      const int apiTop = feature.apis[static_cast<int>(api)].maxLevel;
      const int maxLevel = (apiTop >= 0) ? std::min(top, apiTop) : top;
      return std::clamp(level, 0, std::max(0, maxLevel));
    }

    // The default the feature registers for the API: the level of the Enhanced visual preset.
    int EnhancedLevel(
      const Feature& feature,
      const Api api
    )
    {
      const int apiDefault = feature.apis[static_cast<int>(api)].defaultLevel;
      return LimitLevel(feature, api, apiDefault >= 0 ? apiDefault : feature.defaultLevel);
    }

    // Issue #553: -1 decides from the device whether the graphics card is a weak one, 0 and 1 force the answer (to
    // test the other defaults, or for a card the rule misjudges).
    int ren_LowPowerGpu = -1;
    TConVar<int> gTConVar_ren_LowPowerGpu(
      "ren_LowPowerGpu",
      "Whether the engine treats the graphics card as a weak one, whose new profiles start on the Balanced visual "
      "preset: -1 (the default) an integrated GPU, one with less than 2.5 GiB of its own memory, or a computer with a "
      "battery (a laptop), 0 never, 1 always. "
      "Read once, when the render features are first asked for after the device starts, which is before /con runs: "
      "at startup use /lowpowergpu 0|1.",
      &ren_LowPowerGpu
    );

    // The graphics card, read from the device the first time it can answer, and the engine's verdict on it. Fixed from
    // then on, so the defaults don't change under a running options screen.
    struct ActiveGpu
    {
      bool decided = false;
      GpuFacts facts;
      std::string adapter;
      GpuVerdict verdict;
    };

    const ActiveGpu& Gpu()
    {
      static ActiveGpu gpu;
      if (gpu.decided) {
        return gpu;
      }
      // /lowpowergpu 0|1 on the command line: the decision comes before the first frame, where /con would run.
      static bool commandLineRead = false;
      if (!commandLineRead) {
        commandLineRead = true;
        fa::vector<fa::string> args;
        if (CFG_GetArgOption("/lowpowergpu", 1U, &args) && !args.empty()) {
          const std::string value = args[0].c_str();
          if (value == "0" || value == "1" || value == "-1") {
            ren_LowPowerGpu = std::stoi(value);
          } else {
            gpg::Warnf(
              "/lowpowergpu %s is not 0, 1 or -1; the graphics card is classed from the device", value.c_str()
            );
          }
        }
      }
      gpg::gal::Device* const device = gpg::gal::Device::GetInstance();
      gpg::gal::DeviceRuntimeInfo info;
      const bool known = ActiveApiKnown() && device != nullptr && device->GetRuntimeInfo(info);
      if (!known) {
        // Asked again once the device answers; until then only a forced answer (ren_LowPowerGpu 0 or 1) counts.
        static ActiveGpu early;
        early.verdict = ClassifyGpu(GpuFacts{}, ren_LowPowerGpu);
        return early;
      }
      gpu.decided = true;
      gpu.facts.known = known;
      gpu.facts.integrated = info.integratedGpu;
      gpu.facts.dedicatedVideoMemory = info.dedicatedVideoMemory;
      gpu.facts.battery = platform::power::HasBattery();
      gpu.adapter = info.adapter.c_str();
      gpu.verdict = ClassifyGpu(gpu.facts, ren_LowPowerGpu);
      gpg::Logf(
        "render features: graphics card '%s' (%s, %llu MiB of its own memory%s): %s%s%s%s",
        gpu.adapter.c_str(),
        gpu.facts.integrated ? "integrated" : "discrete",
        static_cast<unsigned long long>(gpu.facts.dedicatedVideoMemory >> 20U),
        gpu.facts.battery ? ", computer with a battery" : "",
        gpu.verdict.lowPower ? "weak, new settings start on the Balanced preset" : "new settings start on Enhanced",
        gpu.verdict.reason.empty() ? "" : " (",
        gpu.verdict.reason.c_str(),
        gpu.verdict.reason.empty() ? "" : ")"
      );
      return gpu;
    }

    // The level of the state with key `key`, limited to the API; -1 when the feature has no such state.
    int LevelOfKey(
      const Feature& feature,
      const Api api,
      const char* const key
    )
    {
      if (key == nullptr) {
        return -1;
      }
      for (std::size_t i = 0; i < feature.states.size(); ++i) {
        if (feature.states[i].key == key) {
          return LimitLevel(feature, api, static_cast<int>(i));
        }
      }
      return -1;
    }

    // The level preset `preset` gives the feature on the API: its table entry (VisualPreset.cpp), or the registered
    // default when the preset leaves it there.
    int PresetLevel(
      const Feature& feature,
      const Api api,
      const VisualPreset preset
    )
    {
      const int level = LevelOfKey(feature, api, PresetStateKey(feature.key, preset));
      return level >= 0 ? level : EnhancedLevel(feature, api);
    }

    // The preset a profile that holds nothing starts on.
    VisualPreset StartingPreset()
    {
      return Gpu().verdict.lowPower ? VisualPreset::Balanced : VisualPreset::Enhanced;
    }

    // What a profile that holds nothing for the feature gets: the level of the starting preset.
    int DefaultLevel(
      const Feature& feature,
      const Api api
    )
    {
      if (feature.visualPreset) {
        return std::max(0, LevelOfKey(feature, api, VisualPresetKey(StartingPreset())));
      }
      return PresetLevel(feature, api, StartingPreset());
    }

    // The state key a profile holds for `key` in `saved` (the profile's options table), or "" when it holds none or
    // the table is missing. Numbers are written as the options screen stores the numeric keys (0, -1, 3).
    std::string HeldKey(
      const LuaPlus::LuaObject& saved,
      const char* const key
    )
    {
      if (!saved.IsTable()) {
        return std::string();
      }
      const LuaPlus::LuaObject value = saved[key];
      if (value.IsNumber()) {
        char text[32]{};
        std::snprintf(text, sizeof(text), "%.0f", value.GetNumber());
        return text;
      }
      if (value.IsString()) {
        return value.GetString();
      }
      return std::string();
    }

    // The preset the profile's values (or the defaults it will get) match, for the preset entry's default.
    VisualPreset ProfilePreset(
      const Api api,
      const LuaPlus::LuaObject& saved
    )
    {
      std::vector<PresetMatchEntry> entries;
      for (const Feature& feature : Registry()) {
        if (feature.visualPreset || !InVisualPresets(feature.key) || !Supported(feature, api)) {
          continue;
        }
        if (feature.needsRayTracing) {
          gpg::gal::Device* const device = gpg::gal::Device::GetInstance();
          if (device == nullptr || (device->GetGpuDrivenFeatures() & gpg::gal::kGpuFeatureRayQuery) == 0U) {
            continue;
          }
        }
        PresetMatchEntry entry;
        entry.held = HeldKey(saved, feature.key.c_str());
        if (entry.held.empty()) {
          entry.held = feature.states[static_cast<std::size_t>(DefaultLevel(feature, api))].key;
        }
        entry.original =
          feature.states[static_cast<std::size_t>(PresetLevel(feature, api, VisualPreset::Original))].key;
        entry.balanced =
          feature.states[static_cast<std::size_t>(PresetLevel(feature, api, VisualPreset::Balanced))].key;
        entry.enhanced = feature.states[static_cast<std::size_t>(EnhancedLevel(feature, api))].key;
        entries.push_back(std::move(entry));
      }
      return MatchVisualPreset(entries.data(), entries.size());
    }

  } // namespace
  namespace detail
  {
    [[nodiscard]] moho::CScrLuaInitFormSet& UserLuaInitSet()
    {
      if (moho::CScrLuaInitFormSet* const set = moho::SCR_FindLuaInitFormSet("User"); set != nullptr) {
        return *set;
      }
      static moho::CScrLuaInitFormSet fallbackSet("User");
      return fallbackSet;
    }

    // GetRenderFeatures([profileOptions]) -> { api = "d3d12", rayTracing = true, gpu = { ... }, startingPreset,
    // features = { { key, title, tip, console, default, restart, states = { { text, key }, ... }, presets }, ... } }
    // Only the features the active API supports, each with the states and the default of that API; the unsupported
    // ones are listed in `unsupported` with the reason, so that the Options screen can say why a setting is missing.
    // The defaults are the engine's decision for this graphics card (issue #553): the starting preset's levels. A
    // feature the visual presets set carries the key each preset gives it (`presets`), and the preset entry itself
    // (`visualPreset`) has as its default the preset `profileOptions` (the profile's options table, raw) matches.
    int cfunc_GetRenderFeaturesL(
      LuaPlus::LuaState* const state
    )
    {
      const Api api = ActiveApi();
      LuaPlus::LuaObject saved;
      if (lua_gettop(state->m_state) >= 1 && lua_istable(state->m_state, 1)) {
        saved = LuaPlus::LuaObject(LuaPlus::LuaStackObject(state, 1));
      }
      LuaPlus::LuaObject result;
      result.AssignNewTable(state, 0, 0);
      // Before the device exists the API is not known: an empty name and no features, so that the caller asks again
      // later.
      result.SetString("api", ActiveApiKnown() ? ApiName(api) : "");
      // Whether the device traces rays (inline ray queries): the options of the ray-traced shadows and occlusion are
      // shown only where it does.
      gpg::gal::Device* const device = gpg::gal::Device::GetInstance();
      const bool rayTracing =
        device != nullptr && (device->GetGpuDrivenFeatures() & gpg::gal::kGpuFeatureRayQuery) != 0U;
      result.SetBoolean("rayTracing", rayTracing);
      // The graphics card and the engine's verdict on it: a weak one (integrated, or little memory of its own) or a
      // laptop starts new profiles on the Balanced preset.
      if (ActiveApiKnown()) {
        const ActiveGpu& gpu = Gpu();
        LuaPlus::LuaObject gpuInfo;
        gpuInfo.AssignNewTable(state, 0, 0);
        gpuInfo.SetString("adapter", gpu.adapter.c_str());
        gpuInfo.SetBoolean("integrated", gpu.facts.integrated);
        gpuInfo.SetBoolean("battery", gpu.facts.battery);
        gpuInfo.SetNumber("dedicatedMiB", static_cast<float>(gpu.facts.dedicatedVideoMemory >> 20U));
        gpuInfo.SetBoolean("lowPower", gpu.verdict.lowPower);
        gpuInfo.SetString("reason", gpu.verdict.reason.c_str());
        result.SetObject("gpu", gpuInfo);
        result.SetString("startingPreset", VisualPresetKey(StartingPreset()));
      }
      LuaPlus::LuaObject list;
      list.AssignNewTable(state, 0, 0);
      LuaPlus::LuaObject missing;
      missing.AssignNewTable(state, 0, 0);
      int listIndex = 1;
      int missingIndex = 1;
      for (const Feature& feature : Features()) {
        if (!ActiveApiKnown()) {
          break;
        }
        const ApiSupport& support = feature.apis[static_cast<int>(api)];
        const bool noRays = feature.needsRayTracing && support.supported && !rayTracing;
        if (!support.supported || noRays) {
          LuaPlus::LuaObject entry;
          entry.AssignNewTable(state, 0, 0);
          entry.SetString("key", feature.key.c_str());
          entry.SetString("title", feature.title.c_str());
          entry.SetString("reason", noRays ? "needs a graphics card that can trace rays" : support.reason.c_str());
          missing.SetObject(missingIndex++, entry);
          continue;
        }
        LuaPlus::LuaObject entry;
        entry.AssignNewTable(state, 0, 0);
        entry.SetString("key", feature.key.c_str());
        entry.SetString("title", feature.title.c_str());
        std::string tip = feature.tip;
        if (!support.reason.empty()) {
          tip += " (" + support.reason + ")";
        }
        entry.SetString("tip", tip.c_str());
        entry.SetString("console", feature.console.c_str());
        entry.SetString("after", feature.after.c_str());
        entry.SetBoolean("numericKeys", feature.numericKeys);
        entry.SetBoolean("restart", feature.needsRestart);
        const int top = LimitLevel(feature, api, static_cast<int>(feature.states.size()) - 1);
        const int defaultLevel = DefaultLevel(feature, api);
        if (feature.visualPreset) {
          entry.SetBoolean("visualPreset", true);
          entry.SetString("default", VisualPresetKey(ProfilePreset(api, saved)));
        } else {
          entry.SetString("default", feature.states[static_cast<std::size_t>(defaultLevel)].key.c_str());
        }
        if (InVisualPresets(feature.key)) {
          LuaPlus::LuaObject presets;
          presets.AssignNewTable(state, 0, 0);
          for (const VisualPreset preset : {VisualPreset::Original, VisualPreset::Balanced, VisualPreset::Enhanced}) {
            const int level = PresetLevel(feature, api, preset);
            presets.SetString(VisualPresetKey(preset), feature.states[static_cast<std::size_t>(level)].key.c_str());
          }
          entry.SetObject("presets", presets);
        }
        // A feature stored under a new key: the options screen (optionslogic.lua) gives a profile that holds nothing
        // under it the state of the former key as its default. Not read here: an option missing from the profile is
        // read through its default, which asks this function again.
        entry.SetString("formerKey", feature.formerKey.c_str());
        entry.SetString("formerKeyDropped", feature.formerKeyDropped.c_str());
        LuaPlus::LuaObject states;
        states.AssignNewTable(state, 0, 0);
        for (int level = 0; level <= top; ++level) {
          LuaPlus::LuaObject stateEntry;
          stateEntry.AssignNewTable(state, 0, 0);
          stateEntry.SetString("text", feature.states[static_cast<std::size_t>(level)].text.c_str());
          stateEntry.SetString("key", feature.states[static_cast<std::size_t>(level)].key.c_str());
          stateEntry.SetString("value", feature.states[static_cast<std::size_t>(level)].value.c_str());
          stateEntry.SetNumber("level", static_cast<float>(level));
          states.SetObject(level + 1, stateEntry);
        }
        entry.SetObject("states", states);
        list.SetObject(listIndex++, entry);
      }
      result.SetObject("features", list);
      result.SetObject("unsupported", missing);
      result.PushStack(state);
      return 1;
    }

    int cfunc_GetRenderFeatures(
      lua_State* const luaContext
    )
    {
      return cfunc_GetRenderFeaturesL(moho::SCR_ResolveBindingState(luaContext));
    }
  } // namespace detail

  Api ApiFromDevice(
    const gpg::gal::DeviceApi api
  ) noexcept
  {
    switch (api) {
    case gpg::gal::DeviceApi::Direct3D9:
      return Api::D3D9;
    case gpg::gal::DeviceApi::Direct3D10:
      return Api::D3D10;
    case gpg::gal::DeviceApi::Direct3D11:
      return Api::D3D11;
    case gpg::gal::DeviceApi::Direct3D12:
      return Api::D3D12;
    case gpg::gal::DeviceApi::Vulkan:
      return Api::Vulkan;
    default:
      return Api::D3D11;
    }
  }

  const char* ApiName(
    const Api api
  ) noexcept
  {
    switch (api) {
    case Api::D3D9:
      return "d3d9";
    case Api::D3D10:
      return "d3d10";
    case Api::D3D11:
      return "d3d11";
    case Api::D3D12:
      return "d3d12";
    case Api::Vulkan:
      return "vulkan";
    default:
      return "unknown";
    }
  }

  void RegisterFeature(
    const Feature& feature
  )
  {
    if (feature.key.empty() || feature.states.size() < 2U) {
      return;
    }
    std::vector<Feature>& registry = Registry();
    for (Feature& existing : registry) {
      if (existing.key == feature.key) {
        existing = feature;
        return;
      }
    }
    registry.push_back(feature);
  }

  const std::vector<Feature>& Features()
  {
    return Registry();
  }

  const Feature* FindFeature(
    const std::string& key
  )
  {
    for (const Feature& feature : Registry()) {
      if (feature.key == key) {
        return &feature;
      }
    }
    return nullptr;
  }

  void SetActiveApi(
    const gpg::gal::DeviceApi api
  ) noexcept
  {
    gActive = ApiFromDevice(api);
    gActiveKnown = true;
  }

  Api ActiveApi() noexcept
  {
    return gActive;
  }

  bool ActiveApiKnown() noexcept
  {
    return gActiveKnown;
  }

  bool Supported(
    const Feature& feature,
    const Api api
  ) noexcept
  {
    return feature.apis[static_cast<int>(api)].supported;
  }

  int FeatureLevel(
    const std::string& key,
    const Api api,
    const bool fromOption
  )
  {
    const Feature* const feature = FindFeature(key);
    if (feature == nullptr || !Supported(*feature, api)) {
      return -1;
    }
    int level = DefaultLevel(*feature, api);
    // A profile stores numeric keys as numbers, which the string read below would refuse: the options screen applies
    // such a feature (its set function), the level here is the default.
    if (fromOption && !feature->numericKeys) {
      fa::string chosen = moho::OPTIONS_GetString(feature->key.c_str());
      if (chosen.empty() && !feature->formerKey.empty()) {
        chosen = moho::OPTIONS_GetString(feature->formerKey.c_str());
        if (chosen == feature->formerKeyDropped.c_str()) {
          chosen = fa::string();
        }
      }
      if (!chosen.empty()) {
        for (std::size_t i = 0; i < feature->states.size(); ++i) {
          if (feature->states[i].key == chosen.c_str()) {
            level = LimitLevel(*feature, api, static_cast<int>(i));
            break;
          }
        }
      }
    }
    return level;
  }

  int FeaturePresetLevel(
    const Feature& feature,
    const Api api,
    const VisualPreset preset
  )
  {
    return PresetLevel(feature, api, preset);
  }

  void ApplyStartupSettings()
  {
    const Api api = ActiveApi();
    for (const Feature& feature : Registry()) {
      if (!Supported(feature, api)) {
        gpg::Logf(
          "render feature %s: not supported on %s (%s)",
          feature.key.c_str(),
          ApiName(api),
          feature.apis[static_cast<int>(api)].reason.c_str()
        );
        continue;
      }
      const int level = FeatureLevel(feature.key, api);
      gpg::Logf(
        "render feature %s on %s: level %d (%s)",
        feature.key.c_str(),
        ApiName(api),
        level,
        feature.states[static_cast<std::size_t>(level)].key.c_str()
      );
      if (feature.apply != nullptr) {
        feature.apply(level);
      }
    }
  }
} // namespace moho::render

namespace
{
  // As the camera's definitions: a binder is built (and joins the User Lua init-form set) when something names it; this
  // object does, before main, so that GetRenderFeatures exists in the user interface's Lua state.
  struct RenderFeaturesLuaBootstrap
  {
    RenderFeaturesLuaBootstrap()
    {
      static moho::CScrLuaBinder binder(
        moho::render::detail::UserLuaInitSet(),
        "GetRenderFeatures",
        &moho::render::detail::cfunc_GetRenderFeatures,
        nullptr,
        "<global>",
        "GetRenderFeatures() - the renderer features of the active graphics API, for the Options screen"
      );
      (void)binder;
    }
  } gRenderFeaturesLuaBootstrap;
} // namespace
