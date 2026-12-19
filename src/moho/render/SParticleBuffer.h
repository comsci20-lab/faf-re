// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>
#include <cstdint>

#include <memory>

namespace scfa::gal
{
  class IndexBuffer;
  class VertexBuffer;
  class VertexFormat;
} // namespace scfa::gal

namespace moho
{
  class ParticleBuffer
  {
  public:
    struct Instanced
    {
      std::uint8_t data[0x5C];
    };
    static_assert(sizeof(Instanced) == 0x5C, "ParticleBuffer::Instanced size must be 0x5C");

    /**
     * Initializes particle-buffer state lanes and null GPU resource handles.
     */
    ParticleBuffer();

    /**
     * Tears down particle-buffer runtime state and releases retained GPU resources.
     */
    virtual ~ParticleBuffer();

    /**
     * Releases all retained GPU handles and clears count/initialized lanes.
     */
    void Shutdown();

    /**
     * Releases all retained GPU handles and clears initialized lane only.
     */
    void Reset();

    /**
     * Returns configured maximum particle count.
     */
    [[nodiscard]] int Size() const;

    /**
     * Ensures particle GPU resources exist, then locks instance data from start.
     */
    [[nodiscard]] Instanced* Lock(int count);

    /**
     * Ensures particle GPU resources exist, then locks one instance-data subrange.
     */
    [[nodiscard]] Instanced* Lock(int start, int count);

    /**
     * Ensures particle GPU resources exist, then unlocks instance data stream.
     */
    void UnlockInstanceBuffer();

    /**
     * Binds particle instance/quad buffers and renders one instanced-pass chain.
     */
    void Render(int count, int startIndex);

    /**
     * Added in our engine implementation (`ren_ParticleBatch`): `Render`, but with the instance data read from
     * `instances` (the same layout) instead of this buffer's own.
     */
    void RenderInstances(const std::shared_ptr<scfa::gal::VertexBuffer>& instances, int count, int startIndex);

  public:
    int mMaxParticles;
    bool mInitialized;
    std::shared_ptr<scfa::gal::VertexFormat> mVertexFormat;
    std::shared_ptr<scfa::gal::VertexBuffer> mQuadVertexBuffer;
    std::shared_ptr<scfa::gal::VertexBuffer> mInstanceVertexBuffer;
    std::shared_ptr<scfa::gal::IndexBuffer> mQuadIndexBuffer;

  private:
    /**
     * Lazily creates particle vertex/index GPU resources and seeds static quad data.
     */
    [[nodiscard]] bool Initialize();
  };
} // namespace moho
