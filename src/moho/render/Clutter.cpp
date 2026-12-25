// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/Clutter.h"

#include "legacy/containers/Vector.h"
#include "scfa/core/containers/String.h"
#include "lua/LuaObject.h"
#include "lua/LuaTableIterator.h"
#include "moho/mesh/Mesh.h"
#include "moho/math/MathReflection.h"
#include "moho/resource/blueprints/RPropBlueprint.h"
#include "moho/render/camera/GeomCamera3.h"
#include "moho/sim/CRandomStream.h"
#include "moho/sim/CWldMap.h"
#include "moho/sim/CWldSession.h"
#include "moho/sim/RRuleGameRules.h"
#include "moho/sim/STIMap.h"

#include <algorithm>
#include <mutex>
#include <cmath>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>

namespace
{
  [[nodiscard]] moho::RRuleGameRules* GetActiveRules() noexcept
  {
    const moho::CWldSession* const session = moho::WLD_GetActiveSession();
    return session ? session->mRules : nullptr;
  }

  [[nodiscard]] moho::STIMap* GetTerrainTypeMap() noexcept
  {
    const moho::CWldSession* const session = moho::WLD_GetActiveSession();
    if (!session || !session->mWldMap || !session->mWldMap->mTerrainRes) {
      return nullptr;
    }

    return session->mWldMap->mTerrainRes->mMap;
  }

  [[nodiscard]] float NextGlobalRandomSignedUnit()
  {
    std::lock_guard<std::mutex> randomLock(moho::math_GlobalRandomMutex);
    const std::uint32_t randomWord = moho::math_GlobalRandomStream.twister.NextUInt32();
    constexpr double kInvTwoTo31 = 4.656612873077392578125e-10;
    return static_cast<float>(static_cast<double>(randomWord) * kInvTwoTo31 - 1.0);
  }

  [[nodiscard]] float NextGlobalRandomUnit()
  {
    std::lock_guard<std::mutex> randomLock(moho::math_GlobalRandomMutex);
    const std::uint32_t randomWord = moho::math_GlobalRandomStream.twister.NextUInt32();
    constexpr double kInvTwoTo32 = 2.3283064365386962890625e-10;
    return static_cast<float>(static_cast<double>(randomWord) * kInvTwoTo32);
  }

  [[nodiscard]] int AlignDownToEven(
    const int value
  ) noexcept
  {
    return (value % 2 != 0) ? (value - 1) : value;
  }

  [[nodiscard]] int AlignUpToEven(
    const int value
  ) noexcept
  {
    return (value % 2 != 0) ? (value + 1) : value;
  }

  [[nodiscard]] float SampleHeightWordAsWorldUnits(
    const moho::CHeightField& heightField,
    const int x,
    const int z
  ) noexcept
  {
    if (heightField.data == nullptr || heightField.width <= 0 || heightField.height <= 0) {
      return 0.0f;
    }

    const int clampedX = std::clamp(x, 0, heightField.width - 1);
    const int clampedZ = std::clamp(z, 0, heightField.height - 1);
    const std::size_t sampleIndex = static_cast<std::size_t>(clampedZ) * static_cast<std::size_t>(heightField.width) +
      static_cast<std::size_t>(clampedX);

    constexpr float kHeightWordScale = 0.0078125f;
    return static_cast<float>(heightField.data[sampleIndex]) * kHeightWordScale;
  }

  [[nodiscard]] moho::math::AxisAlignedBox3f BuildRegionBoundsFromHeightField(
    const moho::CHeightField& heightField,
    const int x,
    const int z
  )
  {
    const float h00 = SampleHeightWordAsWorldUnits(heightField, x, z);
    const float h01 = SampleHeightWordAsWorldUnits(heightField, x, z + 2);
    const float h10 = SampleHeightWordAsWorldUnits(heightField, x + 2, z);
    const float h11 = SampleHeightWordAsWorldUnits(heightField, x + 2, z + 2);

    const float minHeight = std::min(std::min(h00, h01), std::min(h10, h11));
    const float maxHeight = std::max(std::max(h00, h01), std::max(h10, h11));

    moho::math::AxisAlignedBox3f regionBounds{};
    regionBounds.Min.x = static_cast<float>(x);
    regionBounds.Min.y = minHeight;
    regionBounds.Min.z = static_cast<float>(z);
    regionBounds.Max.x = static_cast<float>(x + 2);
    regionBounds.Max.y = maxHeight;
    regionBounds.Max.z = static_cast<float>(z + 2);
    return regionBounds;
  }

  [[nodiscard]] std::uint8_t GetTerrainTypeAtOrDefault(
    const moho::STIMap& map,
    const int x,
    const int z
  ) noexcept
  {
    if (map.mTerrainType.data == nullptr || map.mTerrainType.width <= 1 || map.mTerrainType.height <= 1) {
      return 1u;
    }

    const int maxSampleX = map.mTerrainType.width - 1;
    const int maxSampleZ = map.mTerrainType.height - 1;
    if (x < 0 || z < 0 || x >= maxSampleX || z >= maxSampleZ) {
      return 1u;
    }

    const std::size_t terrainIndex =
      static_cast<std::size_t>(z) * static_cast<std::size_t>(map.mTerrainType.width) + static_cast<std::size_t>(x);
    return map.mTerrainType.data[terrainIndex];
  }

  /**
   * Appends one seed to a surface's seed vector, growing capacity 1.5x when full. `moho::Clutter::Surface::mSeeds` is
   * `fa::vector< ClutterSurfaceElement>` (`Clutter.h`).
   */
  std::uint32_t AppendSurfaceSeed(
    moho::ClutterSurfaceEntry* const surface,
    const moho::ClutterSurfaceElement& seed
  )
  {
    (void)surface->mSeeds.insert(surface->mSeeds.end(), seed);
    return static_cast<std::uint32_t>(surface->mSeeds.size());
  }
} // namespace

namespace moho
{
  float ren_ClutterRadius = 50.0f;

  ClutterSurfaceElement::ClutterSurfaceElement(
    const float selectionWeight,
    const fa::string& meshBlueprintId
  )
    : selectionWeight(selectionWeight)
  {
    RRuleGameRules* const rules = GetActiveRules();
    if (!rules) {
      return;
    }

    fa::string normalizedPath{};
    scfa::STR_CopyFilename(&normalizedPath, &meshBlueprintId);
    RPropBlueprint* const propBlueprint = rules->GetPropBlueprint(normalizedPath);
    if (!propBlueprint) {
      return;
    }

    uniformScale = propBlueprint->Display.UniformScale;
    meshBlueprint = rules->GetMeshBlueprint(propBlueprint->Display.MeshBlueprint);
  }

  /**
   * Clears the region links and marks the key coordinates unset.
   */
  ClutterRegion::ClutterRegion()
    : mNext(nullptr)
    , mPrev(nullptr)
    , mX(-1)
    , mZ(-1)
  {}

  ClutterRegion::~ClutterRegion()
  {
    ResetState();
  }

  Clutter::Clutter()
  {

    // mSurfaces[256] (moho::ClutterSurfaceEntry, real ctor above) is
    // default-constructed automatically here.

    mCurRegion = nullptr;

    std::memset(mBuffer, 0, sizeof(mBuffer));
  }

  Clutter::~Clutter()
  {
    Shutdown();

    // mSurfaces[256] (moho::ClutterSurfaceEntry, real dtor above) is destroyed
    // automatically as part of this destructor's implicit member teardown.
  }

  /**
   * Runs one clutter update frame by culling stale regions first, then
   * generating new visible region clutter from terrain data.
   */
  void Clutter::Update(
    const GeomCamera3* const camera
  )
  {
    UpdateCurrent(camera);
    GenerateNew(camera);
  }

  /**
   * Returns whether one region AABB is close enough to the camera and inside
   * the camera frustum-solid lane.
   */
  bool Clutter::IsVisible(
    const GeomCamera3* const camera,
    const moho::math::AxisAlignedBox3f& regionBox
  )
  {
    const float centerX = (regionBox.Min.x + regionBox.Max.x) * 0.5f;
    const float centerY = (regionBox.Min.y + regionBox.Max.y) * 0.5f;
    const float centerZ = (regionBox.Min.z + regionBox.Max.z) * 0.5f;

    const float deltaX = centerX - camera->inverseView.r[3].x;
    const float deltaY = centerY - camera->inverseView.r[3].y;
    const float deltaZ = centerZ - camera->inverseView.r[3].z;
    const float centerDistance = std::sqrt((deltaX * deltaX) + (deltaY * deltaY) + (deltaZ * deltaZ));
    if (centerDistance > ren_ClutterRadius) {
      return false;
    }

    return camera->solid2.Intersects(regionBox);
  }

  /**
   * Returns visibility state for one clutter region by delegating to AABB
   * visibility test using the region's box lane.
   */
  bool Clutter::IsVisible(
    const GeomCamera3* const camera,
    const ClutterRegion* const region
  )
  {
    return region != nullptr && IsVisible(camera, region->mBox);
  }

  /**
   * Walks the active-region chain and destroys regions that are outside clutter
   * distance radius or no longer intersect the camera frustum solid.
   */
  void Clutter::UpdateCurrent(
    const GeomCamera3* const camera
  )
  {
    ClutterRegion* currentRegion = mCurRegion;
    while (currentRegion != nullptr) {
      ClutterRegion* const previousRegion = currentRegion->mPrev;
      if (!IsVisible(camera, currentRegion)) {
        DestroyRegion(currentRegion);
      }

      currentRegion = previousRegion;
    }
  }

  /**
   * Scans 2x2 terrain tiles around the camera clutter radius, creates missing
   * visible regions, and populates each region from four sampled terrain types.
   */
  void Clutter::GenerateNew(
    const GeomCamera3* const camera
  )
  {
    (void)MeshRenderer::GetInstance();

    if (GetActiveRules() == nullptr) {
      return;
    }

    STIMap* const terrainMap = GetTerrainTypeMap();
    if (terrainMap == nullptr) {
      return;
    }

    CHeightField* const heightField = terrainMap->GetHeightField();
    if (heightField == nullptr) {
      return;
    }

    const float radius = ren_ClutterRadius;
    const float originX = camera->inverseView.r[3].x;
    const float originZ = camera->inverseView.r[3].z;

    const float probeX0 = originX - radius * camera->view.r[0].z;
    const float probeX1 = originX + radius * camera->view.r[0].x;
    const float probeX2 = originX - radius * camera->view.r[0].x;

    const float probeZ0 = originZ - radius * camera->view.r[2].z;
    const float probeZ1 = originZ + radius * camera->view.r[2].x;
    const float probeZ2 = originZ - radius * camera->view.r[2].x;

    const int xBegin = AlignDownToEven(static_cast<int>(std::min(std::min(probeX0, probeX1), probeX2)));
    const int xEnd = AlignUpToEven(static_cast<int>(std::max(std::max(probeX0, probeX1), probeX2)));
    const int zBegin = AlignDownToEven(static_cast<int>(std::min(std::min(probeZ0, probeZ1), probeZ2)));
    const int zEnd = AlignUpToEven(static_cast<int>(std::max(std::max(probeZ0, probeZ1), probeZ2)));

    for (int x = xBegin; x < xEnd; x += 2) {
      for (int z = zBegin; z < zEnd; z += 2) {
        if (IsCluttered(x, z)) {
          continue;
        }

        const moho::math::AxisAlignedBox3f regionBounds = BuildRegionBoundsFromHeightField(*heightField, x, z);
        if (!IsVisible(camera, regionBounds)) {
          continue;
        }

        ClutterRegion* const region = CreateRegion(x, z, regionBounds);
        if (region == nullptr) {
          continue;
        }

        const std::uint8_t terrain00 = GetTerrainTypeAtOrDefault(*terrainMap, x, z);
        const std::uint8_t terrain01 = GetTerrainTypeAtOrDefault(*terrainMap, x, z + 1);
        const std::uint8_t terrain10 = GetTerrainTypeAtOrDefault(*terrainMap, x + 1, z);
        const std::uint8_t terrain11 = GetTerrainTypeAtOrDefault(*terrainMap, x + 1, z + 1);

        const float density00 =
          static_cast<float>((terrain00 == terrain01) + (terrain00 == terrain10) + (terrain00 == terrain11) + 1) *
          0.25f;
        const float density01 =
          static_cast<float>((terrain01 == terrain00) + (terrain01 == terrain10) + (terrain01 == terrain11) + 1) *
          0.25f;
        const float density10 =
          static_cast<float>((terrain10 == terrain00) + (terrain10 == terrain01) + (terrain10 == terrain11) + 1) *
          0.25f;
        const float density11 =
          static_cast<float>((terrain11 == terrain00) + (terrain11 == terrain01) + (terrain11 == terrain10) + 1) *
          0.25f;

        PopulateRegionClutter(camera, *heightField, region, density00, GetSurface(terrain00));
        PopulateRegionClutter(camera, *heightField, region, density01, GetSurface(terrain01));
        PopulateRegionClutter(camera, *heightField, region, density10, GetSurface(terrain10));
        PopulateRegionClutter(camera, *heightField, region, density11, GetSurface(terrain11));
      }
    }
  }

  /**
   * Probes the region-key RB-tree for one exact `(x,z)` key match.
   */
  bool Clutter::IsCluttered(
    const int x,
    const int z
  )
  {
    return mKeys.contains(ClutterRegionKey(x, z));
  }

  /**
   *   instance through its virtual scalar deleting destructor (slot 0, flag 1).
   */
  void ClutterRegion::ResetState()
  {
    mPrev = nullptr;
    mNext = nullptr;
    mZ = -1;
    mX = -1;

    (void)MeshRenderer::GetInstance();
    for (MeshInstance* const instance : mMap) {
      delete instance;
    }
    mMap.clear();
  }

  const ClutterSurfaceEntry& Clutter::GetSurface(
    const std::uint8_t terrainType
  )
  {
    if (mBuffer[terrainType] != 0u) {
      return mSurfaces[terrainType];
    }

    mBuffer[terrainType] = 1u;
    ClutterSurfaceEntry& surface = mSurfaces[terrainType];

    STIMap* const terrainTypeMap = GetTerrainTypeMap();
    if (!terrainTypeMap) {
      return surface;
    }

    LuaPlus::LuaObject terrainTypeObject = terrainTypeMap->GetTerrainType(terrainType);
    if (!terrainTypeObject.IsTable()) {
      return surface;
    }

    LuaPlus::LuaObject clutterTable = terrainTypeObject["Clutter"];
    if (!clutterTable.IsTable()) {
      return surface;
    }

    surface.density = clutterTable["density"].GetInteger();

    LuaPlus::LuaObject seedsTable = clutterTable["Seeds"];
    if (!seedsTable.IsTable()) {
      return surface;
    }

    for (LuaPlus::LuaTableIterator iter(&seedsTable, 1); !iter.m_isDone; iter.Next()) {
      LuaPlus::LuaObject seedObject(iter.GetValue());
      const char* const meshBlueprintPath = seedObject[2].GetString();
      const float selectionWeight = static_cast<float>(seedObject[1].GetNumber());

      fa::string meshBlueprintId(meshBlueprintPath ? meshBlueprintPath : "");
      (void)AppendSurfaceSeed(&surface, ClutterSurfaceElement(selectionWeight, meshBlueprintId));
    }

    return surface;
  }

  void Clutter::PopulateRegionClutter(
    const GeomCamera3* const camera,
    const CHeightField& heightField,
    ::moho::ClutterRegion* const region,
    const float densityScale,
    const ClutterSurfaceEntry& surface
  )
  {
    (void)camera;
    if (!region) {
      return;
    }

    ClutterSurfaceElement* const seedBegin = surface.mSeeds.begin();
    ClutterSurfaceElement* const seedEnd = surface.mSeeds.end();
    if (!seedBegin || seedEnd <= seedBegin) {
      return;
    }

    MeshRenderer* const meshRenderer = MeshRenderer::GetInstance();
    if (!meshRenderer) {
      return;
    }

    const int seedCount = static_cast<int>(seedEnd - seedBegin);
    const int spawnCount = static_cast<int>(static_cast<float>(surface.density) * densityScale);
    if (spawnCount <= 0) {
      return;
    }

    const float regionBaseX = static_cast<float>(region->mX + 1);
    const float regionBaseZ = static_cast<float>(region->mZ + 1);

    for (int spawnIndex = 0; spawnIndex < spawnCount; ++spawnIndex) {
      const float spawnX = regionBaseX + NextGlobalRandomSignedUnit();
      const float spawnZ = regionBaseZ + NextGlobalRandomSignedUnit();
      const float terrainY = heightField.GetElevation(spawnX, spawnZ);
      const float selection = NextGlobalRandomUnit();

      float weightAccumulator = 0.0f;
      for (int seedIndex = 0; seedIndex < seedCount; ++seedIndex) {
        const ClutterSurfaceElement& seed = seedBegin[seedIndex];
        weightAccumulator += seed.selectionWeight;
        if (weightAccumulator <= selection || !seed.meshBlueprint) {
          continue;
        }

        const moho::math::Vector3f scale(seed.uniformScale, seed.uniformScale, seed.uniformScale);
        MeshInstance* const meshInstance =
          meshRenderer->CreateMeshInstance(0, -1, seed.meshBlueprint, scale, false, {});
        if (!meshInstance) {
          break;
        }

        VTransform stance{};
        stance.orient_.w = 1.0f;
        stance.pos_.x = spawnX;
        stance.pos_.y = terrainY;
        stance.pos_.z = spawnZ;
        meshInstance->SetStance(stance, stance);
        meshInstance->visibilityCamera = camera;

        region->mMap.push_back(meshInstance);
        break;
      }
    }
  }

  /**
   * Detaches one region node from the active doubly-linked chain and updates
   * `mCurRegion` when it points at the removed node.
   */
  void Clutter::UnlinkRegion(
    ClutterRegion* const region
  )
  {
    if (mCurRegion == region) {
      mCurRegion = region->mNext;
    }

    if (region->mPrev != nullptr) {
      region->mPrev->mNext = region->mNext;
    }

    if (region->mNext != nullptr) {
      region->mNext->mPrev = region->mPrev;
    }
  }

  /**
   * Expands the recycle pool in 128-region blocks when needed, takes one recycled region, links it as current, writes
   * coordinates/bounds, and inserts the corresponding key into the region-key tree.
   */
  ClutterRegion* Clutter::CreateRegion(
    const int x,
    const int z,
    const moho::math::AxisAlignedBox3f& box
  )
  {
    constexpr std::uint32_t kRegionPoolCount = 128u;

    if (mList2.empty()) {
      ClutterRegion* const regionPool = new ClutterRegion[kRegionPoolCount];
      mList1.push_back(regionPool);

      for (std::uint32_t index = 0; index < kRegionPoolCount; ++index) {
        mList2.push_back(regionPool + index);
      }
    }

    if (mList2.empty()) {
      return nullptr;
    }

    ClutterRegion* const region = mList2.front();
    mList2.pop_front();

    region->mNext = nullptr;
    region->mPrev = mCurRegion;
    if (mCurRegion != nullptr) {
      mCurRegion->mNext = region;
    }
    mCurRegion = region;

    region->mX = x;
    region->mZ = z;
    region->mBox = box;

    (void)mKeys.insert(ClutterRegionKey(x, z));

    return region;
  }

  void Clutter::DestroyRegion(
    ClutterRegion* const region
  )
  {
    (void)mKeys.erase(ClutterRegionKey(*region));

    UnlinkRegion(region);

    region->ResetState();

    mList2.push_back(region);
  }

  void Clutter::Clear()
  {
    ClutterRegion* currentRegion = mCurRegion;
    while (currentRegion) {
      ClutterRegion* const previous = currentRegion->mPrev;
      DestroyRegion(currentRegion);
      currentRegion = previous;
    }
    mCurRegion = nullptr;

    mKeys.clear();
  }

  /**
   * Forwards to `Shutdown()`.
   */
  void Clutter::Initialize()
  {
    Shutdown();
  }

  void Clutter::Shutdown()
  {
    Clear();
    std::memset(mBuffer, 0, sizeof(mBuffer));

    for (ClutterSurfaceEntry& surface : mSurfaces) {
      surface.mSeeds.clear();
    }

    mList2.clear();

    // Each entry is a 128-region pool block; free the blocks before the nodes
    // that point at them.
    for (ClutterRegion* const block : mList1) {
      delete[] block;
    }
    mList1.clear();
  }
} // namespace moho

namespace moho
{
  /**
   * Builds one region key from a live region's grid coordinates.
   */
  ClutterRegionKey::ClutterRegionKey(
    const ClutterRegion& region
  ) noexcept
    : mX(region.mX)
    , mZ(region.mZ)
  {}
} // namespace moho
