// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "remote/client/GuessRoute.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstring>
#include <string_view>
#include <utility>

#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "moho/sim/STIMap.h"
#include "remote/client/SyncRebuilder.h"

namespace scfa::remote::client
{
  // PredictRoute.cpp's cap values are the sim's.
  static_assert(std::to_underlying(moho::EOccupancyCaps::OC_LAND) == 0x1u);
  static_assert(std::to_underlying(moho::EOccupancyCaps::OC_SEABED) == 0x2u);
  static_assert(std::to_underlying(moho::EOccupancyCaps::OC_SUB) == 0x4u);
  static_assert(std::to_underlying(moho::EOccupancyCaps::OC_WATER) == 0x8u);

  namespace
  {
    /** The footprint the sim uses for an entity: its alternate one while either flag says so (Entity::GetFootprint). */
    [[nodiscard]] const moho::SFootprint& ActiveFootprint(
      const moho::REntityBlueprint& blueprint,
      const moho::SSTIEntityVariableData* const data
    ) noexcept
    {
      const bool alt = data != nullptr && (data->mUsingAltFootprint != 0u || data->mUsingAltFootprintSecondary != 0u);
      return alt ? blueprint.mAltFootprint : blueprint.mFootprint;
    }

    [[nodiscard]] bool HasCategory(
      const moho::REntityBlueprint& blueprint,
      const std::string_view category
    ) noexcept
    {
      return std::ranges::any_of(blueprint.mCategories, [category](const auto& name) {
        return std::ranges::equal(
          std::string_view{name.c_str(), name.size()}, category, [](const char a, const char b) {
          return std::toupper(static_cast<unsigned char>(a)) == std::toupper(static_cast<unsigned char>(b));
        }
        );
      });
    }
  } // namespace

  std::optional<ERouteResult> COwnRouteGuesser::Guess(
    const moho::STIMap& map,
    const CSyncRebuilder& rebuilder,
    const std::uint64_t viewStamp,
    const std::uint32_t id,
    const float fromX,
    const float fromZ,
    const float toX,
    const float toZ,
    std::vector<std::array<float, 2>>& corners
  )
  {
    corners.clear();
    const auto started = std::chrono::steady_clock::now();
    if (map.mHeightField == nullptr) {
      return std::nullopt;
    }
    CSyncRebuilder::SHeldView held;
    if (!rebuilder.FindHeld(id, false, held) || held.blueprint == nullptr) {
      return std::nullopt;
    }
    const moho::SFootprint& footprint = ActiveFootprint(*held.blueprint, held.data);
    const std::int32_t width = map.mHeightField->width - 1;
    const std::int32_t height = map.mHeightField->height - 1;
    if (width <= 0 || height <= 0) {
      return std::nullopt;
    }
    const auto cellKey = [width](const std::int32_t x, const std::int32_t z) {
      return static_cast<std::uint32_t>(z) * static_cast<std::uint32_t>(width) + static_cast<std::uint32_t>(x);
    };
    if (!mTaken || mStamp != viewStamp || mWidth != width || mHeight != height) {
      // The structures this client holds, of every army, on the cells the sim marks for them (their occupy rects or
      // footprints), with the layers their footprints take: every immobile unit but ferry beacons and upgrades, which
      // stand on ground another unit holds (as Unit's construction claims ground).
      mTaken = true;
      mStamp = viewStamp;
      mWidth = width;
      mHeight = height;
      mStructureCells.clear();
      mPassCache.clear();
      std::vector<SOccupyRect> rects;
      std::vector<SCellRect> cells;
      rebuilder.ForEachLive([&](const std::uint32_t entity, const moho::SSTIEntityVariableData& data) {
        CSyncRebuilder::SHeldView other;
        if (
          !rebuilder.FindHeld(entity, false, other) || !other.isUnit || other.blueprint == nullptr || data.mIsDead != 0u
        ) {
          return;
        }
        const auto* const blueprint = static_cast<const moho::RUnitBlueprint*>(other.blueprint);
        const moho::ERuleBPUnitMovementType motion = blueprint->Physics.MotionType;
        if (motion >= moho::RULEUMT_Land && motion <= moho::RULEUMT_AmphibiousFloating) {
          return; // it moves: not part of the ground's shape
        }
        if (HasCategory(*blueprint, "FERRYBEACON") || HasCategory(*blueprint, "UPGRADE")) {
          return;
        }
        const moho::SFootprint& structureFootprint = ActiveFootprint(*blueprint, &data);
        const auto& pos = data.mCurTransform.pos_;
        rects.clear();
        for (const moho::RUnitBlueprintOccupyRect& rect : blueprint->Physics.OccupyRects) {
          rects.push_back(SOccupyRect{rect.CenterOffsetX, rect.CenterOffsetZ, rect.HalfSizeX, rect.HalfSizeZ});
        }
        StructureCells(structureFootprint.mSizeX, structureFootprint.mSizeZ, rects, pos.x, pos.z, cells);
        const std::uint8_t layers = TakenLayers(std::to_underlying(structureFootprint.mOccupancyCaps));
        for (const SCellRect& cell : cells) {
          for (std::int32_t z = std::max(cell.z0, 0); z < std::min(cell.z1, height); ++z) {
            for (std::int32_t x = std::max(cell.x0, 0); x < std::min(cell.x1, width); ++x) {
              mStructureCells[cellKey(x, z)] |= layers;
            }
          }
        }
      });
    }
    SRouteRequest request;
    request.fromX = fromX;
    request.fromZ = fromZ;
    request.toX = toX;
    request.toZ = toZ;
    request.sizeX = std::max<std::int32_t>(1, footprint.mSizeX);
    request.sizeZ = std::max<std::int32_t>(1, footprint.mSizeZ);
    // The footprint's answers, by its sizes, caps and the limits the terrain test reads. Sparse: a search touches a
    // few thousand cells of maps of up to 16 million.
    std::uint64_t signature = static_cast<std::uint64_t>(footprint.mSizeX) |
      (static_cast<std::uint64_t>(footprint.mSizeZ) << 8) |
      (static_cast<std::uint64_t>(std::to_underlying(footprint.mOccupancyCaps)) << 16) |
      (static_cast<std::uint64_t>(static_cast<std::uint8_t>(footprint.mFlags)) << 24);
    for (const float limit : {footprint.mMaxSlope, footprint.mMinWaterDepth, footprint.mMaxWaterDepth}) {
      std::uint32_t bits = 0;
      std::memcpy(&bits, &limit, sizeof(bits));
      signature = signature * 1099511628211ull ^ bits;
    }
    std::unordered_map<std::uint32_t, bool>& answers = mPassCache[signature];
    const bool ignoresStructures = (static_cast<std::uint8_t>(footprint.mFlags) &
                                    static_cast<std::uint8_t>(moho::EFootprintFlags::FPFLAG_IgnoreStructures)) != 0u;
    const auto passable = [&](const std::int32_t x, const std::int32_t z) {
      if (x < 0 || z < 0 || x + request.sizeX > width || z + request.sizeZ > height) {
        return false;
      }
      const auto [known, added] = answers.try_emplace(cellKey(x, z), false);
      if (!added) {
        return known->second;
      }
      // As the sim's mobile test and occupancy filter (OCCUPY_MobileCheck, OCCUPY_Filter): the ground's caps for the
      // footprint, less the layers a structure takes at the footprint's origin cell.
      const moho::SOCellPos cell{static_cast<std::int16_t>(x), static_cast<std::int16_t>(z)};
      const auto caps = static_cast<std::uint8_t>(
        std::to_underlying(moho::OCCUPY_MobileCheck(footprint, map, cell)) &
        std::to_underlying(footprint.mOccupancyCaps)
      );
      const auto taken = mStructureCells.find(cellKey(x, z));
      known->second = CapsLeft(caps, taken != mStructureCells.end() ? taken->second : 0u, ignoresStructures) != 0u;
      return known->second;
    };
    const ERouteResult result = PlanRoute(request, passable, corners);
    ++mCounts[static_cast<std::size_t>(result)];
    mMilliseconds += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    return result;
  }
} // namespace scfa::remote::client
