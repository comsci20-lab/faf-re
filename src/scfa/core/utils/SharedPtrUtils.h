// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <type_traits>
#include <utility>
#include <cstdint>
#include <typeinfo>
#include <new>

#include <memory>
#include <memory>
#include <memory>

namespace moho
{
  /**
   * The bodies live in boost 1.34.1's function_template.hpp; no engine
   * source line maps to them beyond the `boost::function<void(A)>` members
   * that instantiate the template.
   */
  class RScmResource;
  class RScaResource;
  class CHeightField;
  class CMauiFrame;
  class CIntelGrid;
  class CAniPose;
  class CDebugCanvas;
  class CLauncherLink;
  class ISimResources;
  class PathPreviewFinder;
  class MeshMaterial;
  class Mesh;
  struct RMeshBlueprintLOD;
  class MeshBatch;
  class IRenTerrain;
  class CD3DTextureBatcher;
  class CD3DPrimBatcher;
  class ID3DVertexSheet;
  class ShoreCell;
  class MeshInstance;
  class CAniDefaultSkel;
  class LaunchInfoNew;
  class LaunchInfoLoad;
  struct SSessionSaveData;
  class UICommandGraph;
  struct SFileStarCloser;
  struct SParticleBuffer;
  class StatItem;
  template <class T>
  class Stats;
  using Stats_StatItem = Stats<StatItem>;
  struct STrigger;
} // namespace moho

namespace scfa::gal
{
  class TextureD3D9;
  class RenderTargetD3D9;
  class CubeRenderTargetD3D9;
  class DepthStencilTargetD3D9;
  class VertexFormatD3D9;
  class VertexBufferD3D9;
  class IndexBufferD3D9;
  class EffectD3D9;
  class PipelineStateD3D9;
  class EffectD3D10;
  class TextureD3D10;
  class RenderTargetD3D10;
  class CubeRenderTargetD3D10;
  class DepthStencilTargetD3D10;
  class VertexFormatD3D10;
  class VertexBufferD3D10;
  class IndexBufferD3D10;
  class PipelineStateD3D10;
  class EffectTechniqueD3D9;
  class EffectVariableD3D9;
  class EffectTechniqueD3D10;
  class EffectVariableD3D10;
} // namespace scfa::gal

namespace scfa
{
  /**
   * Nothing in the engine catches them by type.
   */
  class BadPtrContainerOperation : public std::exception
  {
  public:
    explicit BadPtrContainerOperation(
      const char* const what
    ) noexcept
      : mWhat(what)
    {}

    [[nodiscard]] const char* what() const noexcept override
    {
      return mWhat;
    }

  private:
    const char* mWhat;
  };

  class BadPointer : public BadPtrContainerOperation
  {
  public:
    BadPointer() noexcept
      : BadPtrContainerOperation("Null pointer not allowed in a pointer container!")
    {}
  };

  /*
   * Per-T binding of `boost::weak_ptr<TWeak>`'s converting constructor
   * from `boost::shared_ptr<TShared>` -- generic across same-type and
   * base/derived-aliasing instantiations.
   *
   * Callers assign the weak_ptr from the shared_ptr (`weak = shared;`); the
   * former per-T wrapper `AssignWeakFromShared` only did that.
   */

  /*
   * `boost::weak_ptr<T>::lock()`, per T: a retained `shared_ptr` while an owner
   * is alive, an empty one after.
   *
   * Callers call `weak.lock()` (formerly through `scfa::LockWeak`).
   */

  /*
   * `boost::enable_shared_from_this<T>::shared_from_this()`, per T.
   *
   * Callers call `shared_from_this()`.
   */

  /*
   * `DeviceD3D9::CreateHeads` calls the first two, `DeviceD3D10::CreateRenderTargets` the
   * third. Each was a per-type `AssignShared<Y>FromRaw` free function.
   *
   * Rebinds one initialized `boost::shared_ptr<T>` to a raw pointee by
   * constructing one new control block and releasing one previous owner.
   *
   * Callers call `shared.reset(raw)`.
   */

  /*
   * Copies one `boost::shared_ptr<T>` into caller-provided output storage.
   *
   * Callers copy-assign the shared_ptr.
   */

  /**
   * The null guard boost's pointer containers put in front of `push_back`. Throws `boost::bad_pointer` carrying "Null
   * pointer in 'push_back()'" rather than letting a null element into the container.
   */
  void EnsurePtrContainerPushBackInputNotNull(const void* inputPointer);

  /*
   * The engine now reaches each one through boost::shared_ptr / weak_ptr's own members; the addresses are kept here so
   * they stay findable.
   *
   * SharedPtrFromRawAdopt (BoostWrappers.h): Adopts an already-retained (px, pi) pair into a boost::shared_ptr without
   * touching the count: the caller's reference becomes the shared_ptr's. - namespace (BoostWrappers.cpp): boost.thread
   * is no longer built: what the engine used of it is src/legacy/thread (fa::mutex, fa::condition, fa::thread);
   * condition_impl's constructor and thread::~thread are cited there. - See `AssignWeakPairFromSharedCore` above.
   * Copies one `(px,pi)` pair and rebinds control ownership by retaining the incoming `pi` then releasing the previous
   * `pi`.
   */
} // namespace scfa
