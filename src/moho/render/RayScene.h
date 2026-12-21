// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

// Added in our engine implementation.
//
// Added in our engine implementation: what the renderer hands the device's ray-traced scene
// (scfa/gal/RayTracing.h) each frame, for the water's traced reflections, ray-traced ambient occlusion and bounce
// light, and the constants they read (scfa/gal/effects/RayTracedShadows.h). Sun shadows always come from the shadow
// map.
//  - Meshes: the shadow pass's whole-view batch (every mesh the light reaches over the view), the
//    materials whose depth pass is plain "Depth", and alpha-tested ones (trees, "DepthClip") with their albedo
//    (ren_RayAlphaMeshes). A skinned mesh is one piece per bone, placed by that bone's palette transform, which is
//    exactly how mesh.fx places it (one bone per vertex).
//  - Terrain: the height field in tiles of 64 x 64 cells, one sample every ceil(cells / 1024) cells (every
//    second on 20 km maps, every fourth on 81 km ones). After the heights change (flattening under buildings,
//    the editor's brushes) the tiles are rehashed, at most kTerrainTilesPerFrame a frame, and the changed ones
//    rebuilt.

#include <array>
#include <cstdint>
#include <map>
#include <vector>

#include <memory>
#include <memory>
#include "scfa/gal/RayTracing.h"
#include "moho/mesh/MeshBatchKey.h"

namespace scfa::gal
{
  class Device;
}

namespace moho
{
  class CHeightField;
  class MeshRenderer;
  class RScmResource;
  struct GeomCamera3;

  class RayScene
  {
  public:
    static RayScene& Instance();

    /** The device traces rays and a feature that reads the scene is on. */
    [[nodiscard]] bool Active() const;

    /**
     * Builds this frame's scene from the shadow pass's whole-view mesh batch and the height field, hands it to the
     * device.
     */
    [[nodiscard]] bool
    Submit(MeshRenderer& meshRenderer, const MeshBatchBucketTree& meshes, const CHeightField* heightField);

    /** Tells the readers there is no scene this frame. */
    static void PublishOff();

  private:
    struct MeshPieces
    {
      std::weak_ptr<RScmResource> resource;
      std::vector<scfa::gal::RayGeometryId> pieces; // per skin bone, or one for an unskinned batch
      bool skinned = false;
      bool incomplete = false; // a piece with triangles got no geometry (out of memory)
    };
    struct TerrainTile
    {
      scfa::gal::RayGeometryId geometry = 0U;
      std::uint64_t hash = 0U;
    };

    void AddMeshes(MeshRenderer& meshRenderer, const MeshBatchBucketTree& meshes);
    /** Frees the pieces of meshes whose resource is gone. */
    void SweepMeshes();
    void AddTerrain(const CHeightField& field);
    /** `alpha`: the pieces carry texture coordinates (an alpha-tested material). */
    [[nodiscard]] MeshPieces* PiecesFor(const std::shared_ptr<RScmResource>& resource, bool skinned, bool alpha);

    scfa::gal::Device* mDevice = nullptr;
    std::uint64_t mEpoch = ~0ULL; // scfa::gal::gRaySceneEpoch the pieces belong to
    std::uint32_t mSweepFrames = 0U;
    std::map<std::pair<const RScmResource*, int>, MeshPieces> mMeshes; // resource, 1 skinned | 2 alpha-tested
    std::vector<std::shared_ptr<scfa::gal::Texture>>
      mAlphaTextures;           // this frame's, indexed by RayInstance::texture - 1
    const CHeightField* mTerrainField = nullptr;
    std::uint64_t mTerrainRevision = ~0ULL;
    int mTerrainStep = 1;
    int mTerrainTilesX = 0;
    int mTerrainTilesZ = 0;
    std::vector<TerrainTile> mTerrainTiles;
    std::size_t mTerrainScan = 0U;     // the next tile to rehash
    std::size_t mTerrainScanLeft = 0U; // tiles still to rehash since the heights last changed
    bool mTerrainComplete = false;     // every tile has its geometry
    std::vector<scfa::gal::RayInstance> mInstances;
    std::vector<std::array<float, 12>> mTransforms;
    std::uint32_t mLoggedFrames = 0U;
    // The bottom-level pieces built this frame (first sight of a mesh) and what they cost the render thread.
    std::uint32_t mBuiltPieces = 0U;
    std::uint32_t mBuiltTriangles = 0U;
    double mBuildMilliseconds = 0.0;
    std::uint32_t mBuildLogs = 0U;
  };
} // namespace moho
