// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <memory>

namespace scfa
{
  class Stream;
}

namespace scfa::gal
{
  class RenderTargetContext;
}

namespace moho
{
  class CD3DDynamicTextureSheet;
  class CD3DDepthStencil;
  class CResourceWatcher;
  class CD3DEffect;
  class CD3DIndexSheet;
  class ID3DRenderTarget;
  class CD3DRenderTarget;
  class CD3DVertexFormat;
  class CD3DVertexSheet;
  class CD3DVertexStream;
  class PrefetchData;
  class RD3DTextureResource;

  class ID3DDeviceResources
  {
  public:
    using RenderTargetHandle = std::shared_ptr<CD3DRenderTarget>;
    using DepthStencilHandle = std::shared_ptr<CD3DDepthStencil>;
    using DynamicTextureSheetHandle = std::shared_ptr<CD3DDynamicTextureSheet>;
    using TextureResourceHandle = std::shared_ptr<RD3DTextureResource>;
    using PrefetchDataHandle = std::shared_ptr<PrefetchData>;

    ID3DDeviceResources();

    /**
     * Updates global mip-skip level and reloads tracked textures.
     */
    virtual void SetSkipMipLevels(int mipSkipLevels) = 0;

    /**
     * Returns current global mip-skip level.
     */
    virtual int GetSkipMipLevels() const = 0;

    /**
     * Creates one render-target wrapper from width/height/format.
     */
    virtual RenderTargetHandle&
    CreateRenderTarget(RenderTargetHandle& outTarget, int width, int height, int format) = 0;

    /**
     * Preserves one legacy render-target creation lane using a context payload.
     */
    virtual RenderTargetHandle& Func3(RenderTargetHandle& outTarget, const scfa::gal::RenderTargetContext& context) = 0;

    /**
     * Creates one depth-stencil wrapper from width/height/format.
     */
    virtual DepthStencilHandle&
    CreateDepthStencil(DepthStencilHandle& outDepthStencil, int width, int height, int format) = 0;

    /**
     * Returns one cached vertex format for the requested format token.
     */
    virtual CD3DVertexFormat* GetVertexFormat(int formatToken) = 0;

    /**
     * Creates one new vertex-sheet wrapper with internally owned streams.
     */
    virtual CD3DVertexSheet*
    NewVertexSheet(std::uint32_t streamUsageToken, int streamFrequencyToken, CD3DVertexFormat* vertexFormat) = 0;

    /**
     * Creates one index-sheet wrapper.
     */
    virtual CD3DIndexSheet* CreateIndexSheet(bool dynamicUsage, int size) = 0;

    /**
     * Creates one vertex-stream wrapper from requested format stride lanes.
     */
    virtual CD3DVertexStream*
    Func5(std::uint32_t width, int formatToken, int strideBytes, CD3DVertexFormat* vertexFormat) = 0;

    /**
     * Creates one vertex-sheet wrapper from caller-provided stream array.
     */
    virtual CD3DVertexSheet* Func6(
      std::uint32_t streamUsageToken,
      int streamFrequencyToken,
      CD3DVertexFormat* vertexFormat,
      CD3DVertexStream** streams
    ) = 0;

    /**
     * Resolves one texture resource by path. `resourceWatcher` is forwarded to
     * `RES_GetResource`.
     */
    virtual TextureResourceHandle& GetTexture(
      TextureResourceHandle& outTexture,
      const char* path,
      CResourceWatcher* resourceWatcher,
      bool allowFallback
    ) = 0;

    /**
     * Loads prefetch payload for the requested path.
     */
    virtual PrefetchDataHandle& LoadPrefetchData(PrefetchDataHandle& outPrefetchData, const char* path) = 0;

    /**
     * Preserves one legacy texture-load lane.
     */
    virtual TextureResourceHandle& Func7(TextureResourceHandle& outTexture, const char* path) = 0;

    /**
     * Creates one texture resource from in-memory sheet payload.
     */
    virtual TextureResourceHandle&
    GetTextureSheet(TextureResourceHandle& outTexture, const char* location, void* data, std::size_t size) = 0;

    /**
     * Creates one dynamic texture sheet and links it into dynamic-sheet list lane.
     */
    virtual DynamicTextureSheetHandle&
    CreateDynamicTextureSheet2(DynamicTextureSheetHandle& outSheet, int width, int height, int format) = 0;

    /**
     * Creates one dynamic texture sheet with default usage lane.
     */
    virtual DynamicTextureSheetHandle&
    NewDynamicTextureSheet(DynamicTextureSheetHandle& outSheet, int width, int height, int format) = 0;

    /**
     * Creates one dynamic texture sheet in archive-mode lane.
     */
    virtual DynamicTextureSheetHandle&
    CreateDynamicTextureSheet(DynamicTextureSheetHandle& outSheet, int width, int height, int format) = 0;

    /**
     * Accepts a named shader source and dynamic sheet for shader-based filling.
     */
    virtual bool
    FillDynamicTexture(const char* shaderName, const char* shaderSource, DynamicTextureSheetHandle sheet) = 0;

    /**
     * Copies one render-target surface into a dynamic texture sheet, recreating
     * the destination texture when current dimensions mismatch.
     */
    virtual DynamicTextureSheetHandle& Func10(
      DynamicTextureSheetHandle& outSheet,
      ID3DRenderTarget* sourceRenderTarget,
      DynamicTextureSheetHandle currentSheet
    ) = 0;

    /**
     * Finds one compiled effect entry by name.
     */
    virtual CD3DEffect* FindEffect(const char* effectName) = 0;

    /**
     * Dumps preloaded texture usage lines to a stream.
     */
    virtual void DumpPreloadedTextures(scfa::Stream* stream) = 0;
  };

  /**
   * Added in our engine implementation (dedicated-server plan WPL.4): the device
   * resources' texture lookup with the fallback texture allowed,
   * `D3D_GetDevice()->GetResources()->GetTexture(outTexture, name, 0, true)`, for
   * simulation code (UnitWeapon:DoInstaHit). moho/render/d3d/CD3DDevice.cpp sets it
   * during static initialisation; defined in moho/unit/core/UnitWeapon.cpp. Without a
   * client it is null and there is no texture.
   */
  using DeviceTextureLookupHook = void (*)(ID3DDeviceResources::TextureResourceHandle& outTexture, const char* name);
  extern DeviceTextureLookupHook sDeviceTextureLookup;
} // namespace moho
