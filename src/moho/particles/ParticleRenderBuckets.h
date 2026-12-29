// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "legacy/containers/Set.h"
#include "legacy/containers/Vector.h"
#include <cstddef>
#include <cstdint>

#include "moho/resource/CParticleTexture.h"

namespace moho
{
  class CWorldParticles;
  class ID3DVertexSheet;
  class ParticleBuffer;
  class ScreenCover;
  struct SParticleRenderWorkItem;
  struct SWorldParticle;
  struct SWorldBeam;
  struct SWorldTrail;

  /**
   * One pooled trail-segment render buffer lane owned by `CWorldParticles`.
   */
  struct STrailSegmentBuffer
  {
    ID3DVertexSheet* vertexSheet = nullptr;
    std::uint8_t unknown04_0F[0x0C]{};
    std::uint32_t maxSegments = 0U;
    void* mappedVertexData = nullptr;
    void* cpuVertices = nullptr;        // ren_TrailBatch: our own copy of the vertices
    std::uint64_t writeGeneration = 0U; // Bumped on every upload into cpuVertices (prevents ABA cache hits)
  };

  /**
   * One owner-pool RB-tree node lane for trail segment buffers, preserving the
   * original `left/parent/right + key + color/is-nil` shape.
   */
  /**
   * The trail-segment owner pool is `std::set<STrailSegmentBuffer*>`.
   * Ordering is by raw pointer, so the default `std::less` is the right
   * predicate.
   */
  using TrailSegmentPool = fa::set<STrailSegmentBuffer*>;

  /**
   * Added in our engine implementation: which of a particle technique's versions draws the bucket.
   */
  enum class ParticleTechnique : std::uint8_t
  {
    Plain,
    LowResolution, // `_LR`: into the low-resolution target
    Vertices,      // `_XV`: particles as plain vertices
  };

  /**
   * One world-particle render bucket: everything that decides how a particle is
   * drawn (drag, both textures, technique tag, blend and z modes), the particles
   * waiting to be uploaded, and the work items currently drawing them.
   */
  struct SParticleRenderBucket
  {
    /**
     * Publishes this bucket's drag flag and two textures to their shader variables, then selects `tag` + the blend-mode
     * suffix as the active technique. False when that has no `Vertices` version, as a mod's effect may lack some.
     */
    bool SelectTechnique(ParticleTechnique version) const;

    bool dragEnabled = false; // SWorldParticle::mDragEnabled
    CParticleTexture::TextureResourceHandle texture0;
    CParticleTexture::TextureResourceHandle texture1;
    fa::string tag;
    std::int32_t blendMode = 0;
    std::int32_t zMode = 0;
    fa::vector<SWorldParticle> pendingParticles;
    fa::vector<SParticleRenderWorkItem*> activeWorkItems;
    CWorldParticles* owner = nullptr;
  };

  /**
   * One trail render bucket: the same, for trail ribbons -- no drag flag and no
   * z mode, and the pending lane holds `SWorldTrail` segments.
   */
  struct STrailRenderBucket
  {
    /**
     * Publishes this bucket's two textures to their shader variables, then selects `tag` + the blend-mode suffix as the
     * active technique. Same body as the particle bucket's, without the drag flag and without `_REFRACT`.
     */
    void SelectTechnique() const;

    CParticleTexture::TextureResourceHandle texture0;
    CParticleTexture::TextureResourceHandle texture1;
    fa::string tag;
    std::int32_t blendMode = 0; // blueprint BlendMode
    std::uint32_t renderStartIndex = 0U;
    fa::vector<SWorldTrail> pendingTrails;
    fa::vector<SParticleRenderWorkItem*> activeWorkItems;
    CWorldParticles* owner = nullptr;
  };

  /**
   * Initializes one particle render bucket key/runtime lane from one world
   * particle payload and stores owner context.
   */
  SParticleRenderBucket* InitializeParticleRenderBucketFromWorldParticle(
    SParticleRenderBucket& bucket,
    const SWorldParticle& particle,
    CWorldParticles* owner
  );

  /**
   * Initializes one trail render bucket key/runtime lane from one trail payload
   * and stores owner context.
   */
  STrailRenderBucket*
  InitializeTrailRenderBucketFromTrail(STrailRenderBucket& bucket, const SWorldTrail& trail, CWorldParticles* owner);

  /**
   * Selects the particle technique, then renders active particle work items in
   * reverse order when the current bucket is allowed to draw.
   */
  bool RenderParticleBucket(SParticleRenderBucket& bucket, float frameValue, bool onlyTLight);

  /**
   * Added in our engine implementation (the low-resolution particle path, ParticleLowRes.h): the first half of
   * `RenderParticleBucket` - drops expired work items and uploads the pending particles.
   */
  bool PrepareParticleBucket(SParticleRenderBucket& bucket, float frameValue);

  /**
   * Added in our engine implementation: how the particle path of the low-resolution target (ParticleLowRes.h) sees a
   * draw. The estimate that decides whether a pooled particle buffer holds large quads only routes draws; the vertex
   * shader classifies every quad exactly, so a wrong estimate costs time, never pixels.
   */
  enum class ParticleDrawPass
  {
    Normal,        ///< every quad, the technique the bucket has
    LowResolution, ///< the large quads (the `_LR` technique); buffers without any are not drawn
    SmallOnly, ///< after the composite: buffers that had large quads draw only the small ones, the others draw every
               ///< quad
  };

  /** The camera as the estimate needs it. */
  struct LargeQuadGate
  {
    float viewProjection[16] = {}; ///< row-major, row vectors (the engine's own convention)
    float scaleX = 0.0f;           ///< projection scale times half the viewport, pixels per unit at depth 1
    float scaleY = 0.0f;
    float viewportWidth = 0.0f;
    float viewportHeight = 0.0f;
    float area = 0.0f; ///< pixels^2 at full resolution from which a quad counts as large
  };

  /** What the estimate found: the large quads on the screen, as viewport pixel counts and rectangle. */
  struct LargeQuadStats
  {
    std::uint32_t count = 0U;
    float pixels = 0.0f; ///< their summed area (overdraw included), clipped to the screen
    float left = 1.0e30f;
    float top = 1.0e30f;
    float right = -1.0e30f;
    float bottom = -1.0e30f;
  };

  /**
   * Added in our engine implementation: the second half of `RenderParticleBucket` - selects the technique and draws
   * the prepared bucket.
   */
  void DrawParticleBucket(SParticleRenderBucket& bucket, ParticleDrawPass pass);

  /**
   * Added in our engine implementation: whether buckets are drawn gathered (`ren_ParticleBatch`).
   */
  [[nodiscard]] bool ParticleBatchActive();

  /**
   * Added in our engine implementation: whether gathered buckets are drawn as plain vertices
   * (`ren_ParticleVertices`), as far as the effect has the techniques for it (`ParticleVerticesReady`).
   */
  [[nodiscard]] bool ParticleVerticesWanted();

  /**
   * Added in our engine implementation (`ren_ParticleBatch`): `PrepareParticleBucket`, for a bucket about to be drawn;
   * `GatherParticleBucketsAhead` then writes the gathered runs of all of them at once, before their draws.
   */
  void PrepareParticleBucketAhead(SParticleRenderBucket& bucket, float frameValue);
  void GatherParticleBucketsAhead();

  /**
   * Added in our engine implementation: adds to `stats` the large quads of the prepared bucket's live particles at
   * `time` (tick plus the frame's fraction).
   */
  void ParticleBucketLargeStats(
    const SParticleRenderBucket& bucket,
    const LargeQuadGate& gate,
    float time,
    LargeQuadStats& stats
  );

  /**
   * Added in our engine implementation (`ren_RefractionCopyRect`): adds what the prepared bucket's refracting particles
   * can draw at `time` (tick plus the frame's fraction); the whole view where that isn't known.
   */
  void CoverRefractingBucket(const SParticleRenderBucket& bucket, float time, ScreenCover& cover);

  /**
   * Added in our engine implementation: drops the per-particle copies the estimate above reads (the estimate
   * is no longer made).
   */
  void ReleaseParticleEstimates();

  /**
   * Uploads a bounded batch of pending trail payloads into one trail work-item
   * instance stream for the current frame.
   */
  bool UploadPendingTrailsIntoWorkItem(
    SParticleRenderWorkItem& workItem,
    float frameDelta,
    fa::vector<SWorldTrail>& pendingTrails
  );

  /**
   * Advances active trail work items to the target frame and compacts the
   * active lane while recycling expired entries.
   */
  void PruneExpiredTrailBucketWorkItems(STrailRenderBucket& bucket, float frameValue);

  /**
   * Ensures active trail work items exist for pending trail payloads and uploads
   * data batches until payload is consumed or pool capacity is exhausted.
   */
  bool EnsureAndFillTrailBucketWorkItems(STrailRenderBucket& bucket, float frameDelta);

  /**
   * Selects the trail technique, then renders active trail work items in order
   * when the current bucket is allowed to draw.
   */
  bool RenderTrailBucket(STrailRenderBucket& bucket, float frameValue, bool onlyTLight);

  /**
   * Returns active particle work-item buffers to the owner pool and destroys
   * the work-item objects.
   */
  void RecycleAndDestroyParticleBucketWorkItems(SParticleRenderBucket& bucket);

  /**
   * Releases one particle render bucket runtime lane including key state,
   * pending payload lanes, and active work-item lanes.
   */
  void DestroyParticleRenderBucket(SParticleRenderBucket& bucket);

  /**
   * Returns active trail work-item segment buffers to the owner pool and
   * destroys the work-item objects.
   */
  void RecycleAndDestroyTrailBucketWorkItems(STrailRenderBucket& bucket);

  /**
   * Releases one trail render bucket runtime lane including key state,
   * pending trail payload lanes, and active work-item lanes.
   */
  void DestroyTrailRenderBucket(STrailRenderBucket& bucket);
  void ForgetGatheredTrails(const STrailRenderBucket& bucket);
  void ClearAllGatheredTrails();

  /**
   * Advances active particle work items to the target frame and compacts the
   * active lane while recycling expired entries.
   */
  void PruneExpiredParticleBucketWorkItems(SParticleRenderBucket& bucket, float frameValue);

  /**
   * Ensures active work items exist for pending particle payload and uploads
   * data batches until payload is consumed or pool capacity is exhausted.
   */
  bool EnsureAndFillParticleBucketWorkItems(SParticleRenderBucket& bucket, float frameDelta);
} // namespace moho
