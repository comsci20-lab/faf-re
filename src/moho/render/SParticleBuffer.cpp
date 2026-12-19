// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/render/SParticleBuffer.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

#include "scfa/gal/Device.hpp"
#include "scfa/gal/DrawIndexedContext.hpp"
#include "scfa/gal/IndexBufferContext.hpp"
#include "scfa/gal/VertexBufferContext.hpp"
#include "scfa/gal/DeviceContext.hpp"
#include "scfa/gal/EffectTechnique.hpp"
#include "scfa/gal/IndexBuffer.hpp"
#include "scfa/gal/VertexBuffer.hpp"
#include "scfa/gal/VertexFormat.hpp"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DEffectTechnique.h"

namespace moho
{
  namespace
  {
    constexpr std::array<float, 8> kParticleQuadVertexLane{-1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f};

    constexpr std::array<std::uint32_t, 3> kParticleQuadIndexLane{
      0x00010000u,
      0x00000002u,
      0x00030002u,
    };

    constexpr std::uint32_t kParticleQuadVertexCount = 4U;
    constexpr std::uint32_t kParticleQuadIndexCount = 6U;
  } // namespace

  /**
   * Initializes particle-buffer state lanes and null GPU resource handles.
   */
  ParticleBuffer::ParticleBuffer()
    : mMaxParticles(0)
    , mInitialized(false)
    , mVertexFormat()
    , mQuadVertexBuffer()
    , mInstanceVertexBuffer()
    , mQuadIndexBuffer()
  {}

  /**
   * Tears down particle-buffer runtime state and releases retained GPU resources.
   */
  ParticleBuffer::~ParticleBuffer()
  {
    Shutdown();
  }

  /**
   * Releases all retained GPU handles and clears count/initialized lanes.
   */
  void ParticleBuffer::Shutdown()
  {
    mVertexFormat.reset();
    mQuadVertexBuffer.reset();
    mInstanceVertexBuffer.reset();
    mQuadIndexBuffer.reset();
    mMaxParticles = 0;
    mInitialized = false;
  }

  /**
   * Releases all retained GPU handles and clears initialized lane only.
   */
  void ParticleBuffer::Reset()
  {
    mVertexFormat.reset();
    mQuadVertexBuffer.reset();
    mInstanceVertexBuffer.reset();
    mQuadIndexBuffer.reset();
    mInitialized = false;
  }

  /**
   * Returns configured maximum particle count.
   */
  int ParticleBuffer::Size() const
  {
    return mMaxParticles;
  }

  /**
   * Ensures particle GPU resources exist, then locks instance data from start.
   */
  ParticleBuffer::Instanced* ParticleBuffer::Lock(
    const int count
  )
  {
    if (!Initialize()) {
      return nullptr;
    }

    const int byteCount = count * static_cast<int>(sizeof(Instanced));
    return static_cast<Instanced*>(
      mInstanceVertexBuffer->Lock(0U, static_cast<unsigned int>(byteCount), scfa::gal::MohoD3DLockFlags::Discard)
    );
  }

  /**
   * Ensures particle GPU resources exist, then locks one instance-data subrange.
   */
  ParticleBuffer::Instanced* ParticleBuffer::Lock(
    const int start,
    const int count
  )
  {
    if (!Initialize()) {
      return nullptr;
    }

    const int offsetBytes = start * static_cast<int>(sizeof(Instanced));
    const int sizeBytes = count * static_cast<int>(sizeof(Instanced));
    return static_cast<Instanced*>(mInstanceVertexBuffer->Lock(
      static_cast<unsigned int>(offsetBytes),
      static_cast<unsigned int>(sizeBytes),
      scfa::gal::MohoD3DLockFlags::NoOverwrite
    ));
  }

  /**
   * Ensures particle GPU resources exist, then unlocks instance data stream.
   */
  void ParticleBuffer::UnlockInstanceBuffer()
  {
    if (Initialize()) {
      mInstanceVertexBuffer->Unlock();
    }
  }

  /**
   * Binds particle instance/quad buffers and renders one instanced-pass chain.
   */
  void ParticleBuffer::Render(
    const int count,
    const int startIndex
  )
  {
    if (count <= 0 || !Initialize()) {
      return;
    }

    CD3DDevice* const d3dDevice = D3D_GetDevice();
    auto* const device = scfa::gal::Device::GetInstance();
    CD3DEffect* const effect = d3dDevice->GetCurEffect();

    int renderCount = mMaxParticles - startIndex;
    if (count < renderCount) {
      renderCount = count;
    }
    if (renderCount < 0) {
      renderCount = 0;
    }

    device->SetVertexDeclaration(mVertexFormat);
    device->SetVertexBuffer(0U, mQuadVertexBuffer, renderCount, 0);
    device->SetVertexBuffer(1U, mInstanceVertexBuffer, 1, startIndex);
    device->SetBufferIndices(mQuadIndexBuffer);

    scfa::gal::DrawIndexedContext drawContext;
    drawContext.topology_ = scfa::gal::DrawContext::TOPOLOGY_TRIANGLELIST;
    drawContext.vertexCount_ = kParticleQuadVertexCount;
    drawContext.indexCount_ = kParticleQuadIndexCount;

    scfa::gal::EffectTechnique* const technique = effect->mCurrentTechnique.get();
    const unsigned int passCount = static_cast<unsigned int>(technique->BeginTechnique());
    for (unsigned int passIndex = 0; passIndex < passCount; ++passIndex) {
      technique->BeginPass(static_cast<int>(passIndex));
      device->DrawIndexedPrimitive(&drawContext);
      technique->EndPass();
    }
    technique->EndTechnique();
  }

  void ParticleBuffer::RenderInstances(
    const std::shared_ptr<scfa::gal::VertexBuffer>& instances,
    const int count,
    const int startIndex
  )
  {
    if (count <= 0 || instances == nullptr || !Initialize()) {
      return;
    }

    CD3DDevice* const d3dDevice = D3D_GetDevice();
    auto* const device = scfa::gal::Device::GetInstance();
    CD3DEffect* const effect = d3dDevice->GetCurEffect();

    device->SetVertexDeclaration(mVertexFormat);
    device->SetVertexBuffer(0U, mQuadVertexBuffer, count, 0);
    device->SetVertexBuffer(1U, instances, 1, startIndex);
    device->SetBufferIndices(mQuadIndexBuffer);

    scfa::gal::DrawIndexedContext drawContext;
    drawContext.topology_ = scfa::gal::DrawContext::TOPOLOGY_TRIANGLELIST;
    drawContext.vertexCount_ = kParticleQuadVertexCount;
    drawContext.indexCount_ = kParticleQuadIndexCount;

    scfa::gal::EffectTechnique* const technique = effect->mCurrentTechnique.get();
    const unsigned int passCount = static_cast<unsigned int>(technique->BeginTechnique());
    for (unsigned int passIndex = 0; passIndex < passCount; ++passIndex) {
      technique->BeginPass(static_cast<int>(passIndex));
      device->DrawIndexedPrimitive(&drawContext);
      technique->EndPass();
    }
    technique->EndTechnique();
  }

  /**
   * Lazily creates particle vertex/index GPU resources and seeds static quad data.
   */
  bool ParticleBuffer::Initialize()
  {
    if (mInitialized) {
      return true;
    }

    scfa::gal::Device* const deviceBase = scfa::gal::Device::GetInstance();
    if (deviceBase == nullptr) {
      return false;
    }

    auto* const device = deviceBase;

    std::shared_ptr<scfa::gal::VertexFormat> vertexFormat;
    vertexFormat = device->CreateVertexFormat(19U);
    mVertexFormat = vertexFormat;

    scfa::gal::VertexBufferContext quadVertexContext{};
    quadVertexContext.type_ = 2U;
    quadVertexContext.usage_ = 1U;
    quadVertexContext.vertexCount_ = 4U;
    quadVertexContext.stride_ = 8U;

    std::shared_ptr<scfa::gal::VertexBuffer> quadVertexBuffer;
    quadVertexBuffer = device->CreateVertexBuffer(&quadVertexContext);
    mQuadVertexBuffer = quadVertexBuffer;

    void* const quadVertexData = mQuadVertexBuffer->Lock(0U, 0U, scfa::gal::MohoD3DLockFlags::None);
    // Raw GPU upload: static particle quad vertex blob into the locked buffer.
    std::copy(
      kParticleQuadVertexLane.begin(),
      kParticleQuadVertexLane.end(),
      static_cast<decltype(kParticleQuadVertexLane)::value_type*>(quadVertexData)
    );
    (void)mQuadVertexBuffer->Unlock();

    scfa::gal::VertexBufferContext instanceVertexContext{};
    instanceVertexContext.type_ = 3U;
    instanceVertexContext.usage_ = 2U;
    instanceVertexContext.vertexCount_ = static_cast<unsigned int>(mMaxParticles);
    instanceVertexContext.stride_ = sizeof(Instanced);

    std::shared_ptr<scfa::gal::VertexBuffer> instanceVertexBuffer;
    instanceVertexBuffer = device->CreateVertexBuffer(&instanceVertexContext);
    mInstanceVertexBuffer = instanceVertexBuffer;
    // Changed in our engine implementation (ren_CopyWrittenOnly): each particle is written once at its
    // birth, after the last Lock(count) discard, and every draw reads ranges written since; a new
    // recording copies only those.
    if (instanceVertexBuffer) {
      device->CopyWrittenOnly(*instanceVertexBuffer);
    }

    scfa::gal::IndexBufferContext indexContext{};
    indexContext.type_ = 1U;
    indexContext.format_ = 1U;
    indexContext.size_ = 6U;

    std::shared_ptr<scfa::gal::IndexBuffer> indexBuffer;
    indexBuffer = device->CreateIndexBuffer(&indexContext);
    mQuadIndexBuffer = indexBuffer;

    auto* const indexWords =
      reinterpret_cast<std::uint32_t*>(mQuadIndexBuffer->Lock(0U, 0U, scfa::gal::MohoD3DLockFlags::None));
    indexWords[0] = kParticleQuadIndexLane[0];
    indexWords[1] = kParticleQuadIndexLane[1];
    indexWords[2] = kParticleQuadIndexLane[2];
    (void)mQuadIndexBuffer->Unlock();

    mInitialized = true;
    return mInitialized;
  }
} // namespace moho
