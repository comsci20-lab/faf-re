// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Host tests of the cheaper forms of the full-view passes: the engine's HLSL runs on a software Direct3D 11 device
// (WARP) once as it was and once as the switch makes it, over the same made-up frame, and the two pictures are
// compared. ren_SkySimRows, ren_CloudsSkipEmpty, ren_CloudsQuads, ren_AtmospherePack, ren_AtmosphereQuads,
// ren_AtmosphereSunTiles, ren_HdrUiCut, ren_HdrUiRect, ren_OutputDirect, ren_TaaTiles, ren_WeatherSurfaceTiles,
// ren_WeatherSnowQuads, ren_GrassCullView, ren_GrassCarpetFar, ren_GrassDecalCopies, ren_GrassFrameDirect.

#define NOMINMAX
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <DirectXMath.h>
#include <DirectXPackedVector.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <map>
#include <numeric>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include <gtest/gtest.h>

#include "moho/render/AtmosphereShader.h"
#include "moho/render/GrassCoverBounds.h"
#include "moho/render/GrassCoverShader.h"
#include "moho/render/HdrShader.h"
#include "moho/render/FxaaShader.h"
#include "moho/render/PostShader.h"
#include "moho/render/QuadShare.h"
#include "moho/render/SkyRows.h"
#include "moho/render/SkySimShader.h"
#include "moho/render/TemporalAAShader.h"
#include "moho/render/WeatherShader.h"
#include "moho/render/WeatherSnow.h"
#include "moho/render/lights/GroundOverShader.h"

using Microsoft::WRL::ComPtr;

namespace
{
  // Odd sizes, and a view that lies inside its target.
  constexpr int kWidth = 213;
  constexpr int kHeight = 121;
  constexpr int kLeft = 5;
  constexpr int kTop = 3;
  constexpr int kTargetWidth = kWidth + kLeft + 4;
  constexpr int kTargetHeight = kHeight + kTop + 6;

  struct Colour
  {
    float r, g, b, a;
  };

  enum class Blend
  {
    None,
    Multiply,
    Darken,
    Alpha,
    Add,
    Over, // a premultiplied colour
  };

  struct Buffer
  {
    ComPtr<ID3D11Buffer> buffer;
    ComPtr<ID3D11ShaderResourceView> read;
    ComPtr<ID3D11UnorderedAccessView> write;
  };

  struct Bindings
  {
    std::vector<float> constants;
    ID3D11ShaderResourceView* reads[8]{};
    ID3D11UnorderedAccessView* writes[2]{};
    int left = kLeft; // the view's place in the target
    int top = kTop;
    UINT vertices = 3U; // of a draw
  };

  class Gpu
  {
  public:
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;

    Gpu()
    {
      D3D_FEATURE_LEVEL level{};
      if (
        FAILED(D3D11CreateDevice(
          nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0U, nullptr, 0U, D3D11_SDK_VERSION, &device, &level, &context
        ))
      ) {
        std::printf("no WARP device\n");
      }
    }

    [[nodiscard]] static ComPtr<ID3DBlob> Compile(
      const std::string& source,
      const char* const entry,
      const char* const profile
    )
    {
      static std::map<std::string, ComPtr<ID3DBlob>> sCompiled;
      ComPtr<ID3DBlob>& code = sCompiled[std::string(profile) + entry + source];
      if (code != nullptr) {
        return code;
      }
      ComPtr<ID3DBlob> errors;
      if (
        FAILED(
          D3DCompile(source.data(), source.size(), "frame", nullptr, nullptr, entry, profile, 0U, 0U, &code, &errors)
        )
      ) {
        ADD_FAILURE() << entry << ": " << (errors ? static_cast<const char*>(errors->GetBufferPointer()) : "?");
      }
      return code;
    }

    /** A structured buffer of `elements` of `stride` bytes; without `data` it holds no numbers. */
    [[nodiscard]] Buffer MakeBuffer(
      const std::uint32_t stride,
      const std::size_t elements,
      const void* const data = nullptr
    )
    {
      const std::vector<std::uint32_t> unset(elements * stride / 4U, 0x7FC00000U);
      D3D11_BUFFER_DESC desc{};
      desc.ByteWidth = static_cast<UINT>(elements * stride);
      desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
      desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
      desc.StructureByteStride = stride;
      D3D11_SUBRESOURCE_DATA initial{};
      initial.pSysMem = data != nullptr ? data : unset.data();
      Buffer made;
      device->CreateBuffer(&desc, &initial, &made.buffer);
      device->CreateShaderResourceView(made.buffer.Get(), nullptr, &made.read);
      device->CreateUnorderedAccessView(made.buffer.Get(), nullptr, &made.write);
      return made;
    }

    [[nodiscard]] ComPtr<ID3D11ShaderResourceView> MakeTexture(
      const DXGI_FORMAT format,
      const std::uint32_t texelBytes,
      const void* const data
    )
    {
      D3D11_TEXTURE2D_DESC desc = TargetDesc(format, D3D11_BIND_SHADER_RESOURCE);
      D3D11_SUBRESOURCE_DATA initial{};
      initial.pSysMem = data;
      initial.SysMemPitch = kTargetWidth * texelBytes;
      ComPtr<ID3D11Texture2D> texture;
      ComPtr<ID3D11ShaderResourceView> read;
      device->CreateTexture2D(&desc, &initial, &texture);
      device->CreateShaderResourceView(texture.Get(), nullptr, &read);
      return read;
    }

    void Dispatch(
      const std::string& source,
      const char* const entry,
      const Bindings& bindings,
      const int across,
      const int down,
      const UINT groupsDeep = 1U
    )
    {
      const ComPtr<ID3DBlob> code = Compile(source, entry, "cs_5_0");
      if (code == nullptr) {
        return;
      }
      ComPtr<ID3D11ComputeShader> shader;
      device->CreateComputeShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &shader);
      const ComPtr<ID3D11Buffer> constants = MakeConstants(bindings);
      context->ClearState();
      context->CSSetShader(shader.Get(), nullptr, 0U);
      context->CSSetConstantBuffers(0, 1, constants.GetAddressOf());
      context->CSSetShaderResources(0, 8, bindings.reads);
      context->CSSetUnorderedAccessViews(0, 2, bindings.writes, nullptr);
      context->Dispatch(static_cast<UINT>(across + 7) / 8U, static_cast<UINT>(down + 7) / 8U, groupsDeep);
      context->ClearState();
    }

    /** Draws a pass over the view (these rows and columns of it) of a target that starts as `before`. */
    [[nodiscard]] std::vector<Colour> Draw(
      const std::string& source,
      const char* const vertexEntry,
      const char* const pixelEntry,
      const Bindings& bindings,
      const std::vector<Colour>& before,
      const Blend blend = Blend::None,
      const int firstRow = 0,
      const int endRow = kHeight,
      const int firstColumn = 0,
      const int endColumn = kWidth
    )
    {
      std::vector<Colour> after;
      const ComPtr<ID3DBlob> vertex = Compile(source, vertexEntry, "vs_5_0");
      const ComPtr<ID3DBlob> pixel = Compile(source, pixelEntry, "ps_5_0");
      if (vertex == nullptr || pixel == nullptr) {
        return after;
      }
      ComPtr<ID3D11VertexShader> vertexShader;
      ComPtr<ID3D11PixelShader> pixelShader;
      device->CreateVertexShader(vertex->GetBufferPointer(), vertex->GetBufferSize(), nullptr, &vertexShader);
      device->CreatePixelShader(pixel->GetBufferPointer(), pixel->GetBufferSize(), nullptr, &pixelShader);

      D3D11_TEXTURE2D_DESC desc = TargetDesc(DXGI_FORMAT_R32G32B32A32_FLOAT, D3D11_BIND_RENDER_TARGET);
      D3D11_SUBRESOURCE_DATA initial{};
      initial.pSysMem = before.data();
      initial.SysMemPitch = kTargetWidth * sizeof(Colour);
      ComPtr<ID3D11Texture2D> target;
      ComPtr<ID3D11RenderTargetView> targetWrite;
      device->CreateTexture2D(&desc, &initial, &target);
      device->CreateRenderTargetView(target.Get(), nullptr, &targetWrite);

      D3D11_BLEND_DESC blendDesc{};
      D3D11_RENDER_TARGET_BLEND_DESC& state = blendDesc.RenderTarget[0];
      state.BlendEnable = blend != Blend::None;
      state.SrcBlend = blend == Blend::Multiply ? D3D11_BLEND_ZERO
        : blend == Blend::Alpha                 ? D3D11_BLEND_SRC_ALPHA
                                                : D3D11_BLEND_ONE;
      state.DestBlend = blend == Blend::Multiply        ? D3D11_BLEND_SRC_COLOR
        : blend == Blend::Alpha || blend == Blend::Over ? D3D11_BLEND_INV_SRC_ALPHA
        : blend == Blend::Add                           ? D3D11_BLEND_ONE
                                                        : D3D11_BLEND_ZERO;
      state.BlendOp = blend == Blend::Darken ? D3D11_BLEND_OP_MIN : D3D11_BLEND_OP_ADD;
      state.SrcBlendAlpha = D3D11_BLEND_ONE;
      state.DestBlendAlpha = D3D11_BLEND_ZERO;
      state.BlendOpAlpha = D3D11_BLEND_OP_ADD;
      state.RenderTargetWriteMask = blend == Blend::None ? 0x0FU : 0x07U;
      ComPtr<ID3D11BlendState> blendState;
      device->CreateBlendState(&blendDesc, &blendState);
      D3D11_SAMPLER_DESC samplerDesc{};
      samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
      samplerDesc.AddressU = samplerDesc.AddressV = samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
      samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
      ComPtr<ID3D11SamplerState> sampler;
      device->CreateSamplerState(&samplerDesc, &sampler);

      const ComPtr<ID3D11Buffer> constants = MakeConstants(bindings);
      context->ClearState();
      context->OMSetRenderTargets(1, targetWrite.GetAddressOf(), nullptr);
      context->OMSetBlendState(blendState.Get(), nullptr, 0xFFFFFFFFU);
      const D3D11_VIEWPORT viewport{
        static_cast<float>(bindings.left + firstColumn),
        static_cast<float>(bindings.top + firstRow),
        static_cast<float>(endColumn - firstColumn),
        static_cast<float>(endRow - firstRow),
        0.0f,
        1.0f,
      };
      context->RSSetViewports(1, &viewport);
      context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
      context->VSSetShader(vertexShader.Get(), nullptr, 0U);
      context->PSSetShader(pixelShader.Get(), nullptr, 0U);
      context->VSSetConstantBuffers(0, 1, constants.GetAddressOf());
      context->VSSetShaderResources(0, 8, bindings.reads);
      context->PSSetConstantBuffers(0, 1, constants.GetAddressOf());
      context->PSSetShaderResources(0, 8, bindings.reads);
      context->PSSetSamplers(0, 1, sampler.GetAddressOf());
      context->Draw(bindings.vertices, 0);

      desc.BindFlags = 0U;
      desc.Usage = D3D11_USAGE_STAGING;
      desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
      ComPtr<ID3D11Texture2D> staging;
      device->CreateTexture2D(&desc, nullptr, &staging);
      context->CopyResource(staging.Get(), target.Get());
      D3D11_MAPPED_SUBRESOURCE mapped{};
      if (FAILED(context->Map(staging.Get(), 0U, D3D11_MAP_READ, 0U, &mapped))) {
        return after;
      }
      for (int y = 0; y < kTargetHeight; ++y) {
        const auto* const row = reinterpret_cast<const Colour*>(
          static_cast<const std::uint8_t*>(mapped.pData) + static_cast<std::size_t>(y) * mapped.RowPitch
        );
        after.insert(after.end(), row, row + kTargetWidth);
      }
      context->Unmap(staging.Get(), 0U);
      context->ClearState();
      return after;
    }

    template <class T>
    [[nodiscard]] std::vector<T> Read(
      const Buffer& buffer
    )
    {
      D3D11_BUFFER_DESC desc{};
      buffer.buffer->GetDesc(&desc);
      const std::size_t bytes = desc.ByteWidth;
      desc.BindFlags = 0U;
      desc.MiscFlags = 0U;
      desc.StructureByteStride = 0U;
      desc.Usage = D3D11_USAGE_STAGING;
      desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
      ComPtr<ID3D11Buffer> staging;
      device->CreateBuffer(&desc, nullptr, &staging);
      context->CopyResource(staging.Get(), buffer.buffer.Get());
      D3D11_MAPPED_SUBRESOURCE mapped{};
      std::vector<T> values(bytes / sizeof(T));
      if (SUCCEEDED(context->Map(staging.Get(), 0U, D3D11_MAP_READ, 0U, &mapped))) {
        std::copy_n(static_cast<const T*>(mapped.pData), values.size(), values.begin());
        context->Unmap(staging.Get(), 0U);
      }
      return values;
    }

  private:
    [[nodiscard]] static D3D11_TEXTURE2D_DESC TargetDesc(
      const DXGI_FORMAT format,
      const UINT bind
    )
    {
      D3D11_TEXTURE2D_DESC desc{};
      desc.Width = kTargetWidth;
      desc.Height = kTargetHeight;
      desc.MipLevels = 1;
      desc.ArraySize = 1;
      desc.Format = format;
      desc.SampleDesc.Count = 1;
      desc.BindFlags = bind;
      return desc;
    }

    [[nodiscard]] ComPtr<ID3D11Buffer> MakeConstants(
      const Bindings& bindings
    )
    {
      std::vector<float> padded = bindings.constants;
      padded.resize((std::max<std::size_t>(padded.size(), 4U) + 3U) / 4U * 4U, 0.0f);
      D3D11_BUFFER_DESC desc{};
      desc.ByteWidth = static_cast<UINT>(padded.size() * sizeof(float));
      desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
      D3D11_SUBRESOURCE_DATA initial{};
      initial.pSysMem = padded.data();
      ComPtr<ID3D11Buffer> buffer;
      device->CreateBuffer(&desc, &initial, &buffer);
      return buffer;
    }
  };

  [[nodiscard]] Gpu& TheGpu()
  {
    static Gpu sGpu;
    return sGpu;
  }

  /** A number from 0 to 1 that looks random, the same on every run. */
  [[nodiscard]] float Noise(
    const std::uint32_t seed
  )
  {
    std::uint32_t h = seed * 0x9E3779B1U;
    h = (h ^ (h >> 15U)) * 0x85EBCA77U;
    h = (h ^ (h >> 13U)) * 0xC2B2AE3DU;
    return static_cast<float>((h ^ (h >> 16U)) & 0xFFFFFFU) / static_cast<float>(0xFFFFFF);
  }

  [[nodiscard]] std::size_t Place(
    const int x,
    const int y
  )
  {
    return static_cast<std::size_t>((y + kTop) * kTargetWidth + x + kLeft);
  }

  void Append(
    std::vector<float>& constants,
    const std::initializer_list<float> values
  )
  {
    constants.insert(constants.end(), values);
  }

  void Append(
    std::vector<float>& constants,
    const DirectX::XMMATRIX& matrix
  )
  {
    DirectX::XMFLOAT4X4 rows{};
    DirectX::XMStoreFloat4x4(&rows, matrix);
    constants.insert(constants.end(), &rows.m[0][0], &rows.m[0][0] + 16);
  }

  constexpr float kEye[3] = {120.0f, 60.0f, 90.0f};

  /** A camera over the ground, looking down by `pitch`; `moved` is how far its eye lies beside kEye. */
  struct Camera
  {
    DirectX::XMMATRIX viewProjection{};
    DirectX::XMMATRIX inverse{}; // without the eye's place

    explicit Camera(
      const float pitch,
      const float moved = 0.0f
    )
    {
      using namespace DirectX;
      const XMVECTOR towards = XMVectorSet(0.4f * std::cos(pitch), -std::sin(pitch), 0.9f * std::cos(pitch), 0.0f);
      const XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
      const XMMATRIX projection =
        XMMatrixPerspectiveFovLH(1.0f, static_cast<float>(kWidth) / static_cast<float>(kHeight), 1.0f, 2000.0f);
      const XMMATRIX view = XMMatrixLookToLH(XMVectorSet(kEye[0] + moved, kEye[1], kEye[2], 1.0f), towards, up);
      viewProjection = XMMatrixMultiply(view, projection);
      inverse = XMMatrixInverse(nullptr, XMMatrixMultiply(XMMatrixLookToLH(XMVectorZero(), towards, up), projection));
    }
  };

  /** The depth of the whole target: level ground at 0, sky past its end, and blocks standing nearer in front of both.
   */
  [[nodiscard]] std::vector<float> MakeDepth(
    const Camera& camera
  )
  {
    using namespace DirectX;
    const XMMATRIX forward = XMMatrixInverse(nullptr, camera.inverse);
    std::vector<float> depth(static_cast<std::size_t>(kTargetWidth * kTargetHeight), 1.0f);
    for (int y = 0; y < kHeight; ++y) {
      for (int x = 0; x < kWidth; ++x) {
        const float ndcX = (static_cast<float>(x) + 0.5f) / kWidth * 2.0f - 1.0f;
        const float ndcY = 1.0f - (static_cast<float>(y) + 0.5f) / kHeight * 2.0f;
        XMFLOAT3 ray{};
        XMStoreFloat3(&ray, XMVector3TransformCoord(XMVectorSet(ndcX, ndcY, 1.0f, 1.0f), camera.inverse));
        float along = ray.y < 0.0f ? -kEye[1] / ray.y : 2.0f;
        if ((x / 17 + y / 23) % 5 == 0) {
          along = std::min(along, 0.05f) * 0.7f;
        }
        if (along >= 1.0f) {
          continue;
        }
        XMFLOAT3 clip{};
        XMStoreFloat3(
          &clip, XMVector3TransformCoord(XMVectorSet(ray.x * along, ray.y * along, ray.z * along, 1.0f), forward)
        );
        depth[Place(x, y)] = clip.z;
      }
    }
    return depth;
  }

  /** A picture of smooth shapes with hard edges and some grain, 0 to 1. */
  [[nodiscard]] std::vector<Colour> MakePicture(
    const std::uint32_t seed
  )
  {
    std::vector<Colour> picture(static_cast<std::size_t>(kTargetWidth * kTargetHeight));
    for (int y = 0; y < kTargetHeight; ++y) {
      for (int x = 0; x < kTargetWidth; ++x) {
        const auto at = static_cast<std::uint32_t>(y * kTargetWidth + x);
        const float grain = Noise(at + seed * 100003U) * 0.1f;
        const float wave = 0.5f + 0.4f * std::sin(static_cast<float>(x) * 0.13f + static_cast<float>(seed));
        const float edge = (x / 11 + y / 7) % 3 == 0 ? 0.35f : 0.0f;
        picture[at] = {
          std::clamp(wave - edge + grain, 0.0f, 1.0f),
          std::clamp(0.3f + edge + grain, 0.0f, 1.0f),
          std::clamp(0.9f - wave + grain, 0.0f, 1.0f),
          (x / 9 + y / 9) % 7 == 0 ? 0.8f : 0.0f,
        };
      }
    }
    return picture;
  }

  /** The picture in 8 bits a channel, as a window's target holds it. */
  [[nodiscard]] std::vector<Colour> Rounded(
    std::vector<Colour> picture
  )
  {
    for (Colour& c : picture) {
      for (float* const channel : {&c.r, &c.g, &c.b, &c.a}) {
        *channel = std::floor(std::clamp(*channel, 0.0f, 1.0f) * 255.0f + 0.5f) / 255.0f;
      }
    }
    return picture;
  }

  /** The view's part of a picture row by row, as the anti-aliasing's buffer holds it. */
  [[nodiscard]] std::vector<Colour> ViewOf(
    const std::vector<Colour>& picture
  )
  {
    std::vector<Colour> view;
    for (int y = 0; y < kHeight; ++y) {
      const auto row = picture.begin() + static_cast<std::ptrdiff_t>(Place(0, y));
      view.insert(view.end(), row, row + kWidth);
    }
    return view;
  }

  [[nodiscard]] std::vector<std::uint32_t> Packed(
    const std::vector<Colour>& values
  )
  {
    std::vector<std::uint32_t> words;
    const auto bits = [](const float v) {
      return static_cast<std::uint32_t>(std::lround(std::clamp(v, 0.0f, 1.0f) * 65535.0f));
    };
    for (const Colour& c : values) {
      words.push_back(bits(c.r) | (bits(c.g) << 16U));
      words.push_back(bits(c.b) | (bits(c.a) << 16U));
    }
    return words;
  }

  [[nodiscard]] float Difference(
    const Colour& a,
    const Colour& b
  )
  {
    const float d = std::max({std::abs(a.r - b.r), std::abs(a.g - b.g), std::abs(a.b - b.b), std::abs(a.a - b.a)});
    // std::max drops a value that is no number, so count one as far off
    return std::isfinite(a.r + a.g + a.b + a.a + b.r + b.g + b.b + b.a) ? d : 1.0e9f;
  }

  [[nodiscard]] std::vector<Colour> Filled(
    const Colour& c
  )
  {
    return std::vector<Colour>(static_cast<std::size_t>(kTargetWidth * kTargetHeight), c);
  }

  // --- the computed sky -------------------------------------------------------------------------------------------

  struct Sky
  {
    Bindings bindings;
    Buffer tables[4];
    moho::SkyRows rows;

    explicit Sky(
      const float pitch
    )
    {
      using namespace DirectX;
      const Camera camera(pitch);
      std::vector<float>& c = bindings.constants;
      Append(c, camera.inverse);
      Append(c, {kLeft, kTop, kWidth, kHeight});
      Append(c, {0.35f, 0.25f, 0.9f, 0.05f}); // a low sun ahead
      Append(c, {0.3f, 0.45f, 0.8f, 0.7f});
      Append(c, {0.7f, 0.75f, 0.8f, 1.0f});
      Append(c, {1.0f, 1.0f, 12.0f, 0.6f});
      Append(c, {24.0f, 12.0f, 1.5f, 3.2f});
      Append(c, {2.0f, 1.0f, 60.0f, 0.0f});
      Append(c, {1.0f, 0.9f, 0.8f, 0.0f});
      c.resize(c.size() + 16U + 4U + 36U + 4U, 0.0f);

      const auto table = [](const std::size_t size, const std::uint32_t seed, const float low) {
        std::vector<Colour> values(size);
        for (std::size_t i = 0; i < size; ++i) {
          const auto at = static_cast<std::uint32_t>(i * 4U) + seed;
          values[i] = {low + Noise(at) * 0.4f, low + Noise(at + 1U) * 0.4f, low + Noise(at + 2U) * 0.4f, 0.5f};
        }
        return values;
      };
      const std::vector<Colour> transmittance = table(256U * 64U, 1U, 0.5f);
      const std::vector<Colour> skyView = table(192U * 108U, 77U, 0.1f);
      const std::vector<Colour> noise = table(64U * 64U * 64U, 5U, 0.3f);
      tables[0] = TheGpu().MakeBuffer(16U, transmittance.size(), transmittance.data());
      tables[2] = TheGpu().MakeBuffer(16U, skyView.size(), skyView.data());
      tables[3] = TheGpu().MakeBuffer(16U, noise.size(), noise.data());
      for (int k = 0; k < 4; ++k) {
        bindings.reads[k] = tables[k].read.Get();
      }
      rows = moho::SkyRows::Of(c.data(), kHeight);
    }
  };

  const std::string kSky = moho::kSkySimShaderSource;
  constexpr std::size_t kSkipEmpty = 47U; // SkySimConstants::sunTint's last

  // The clouds' noise as the game makes it, with the most of each cell.
  Buffer CloudNoise(
    const Sky& sky
  )
  {
    Buffer noise = TheGpu().MakeBuffer(16U, 64U * 64U * 64U);
    Bindings make = sky.bindings;
    make.reads[3] = nullptr;
    make.writes[1] = noise.write.Get();
    TheGpu().Dispatch(kSky, "NoiseCS", make, 128, 128, 16U); // groups of 4 x 4 x 4
    TheGpu().Dispatch(kSky, "NoiseCellsCS", make, 128, 128, 16U);
    return noise;
  }
} // namespace

// Under the sky's rows the shader gives exactly the black that is filled there, and some of the view lies there.
TEST(
  FrameChainShaderTests,
  TheSkyIsBlackUnderItsRows
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  for (const float pitch : {0.0f, 0.3f, 0.6f, 1.2f}) {
    const Sky sky(pitch);
    const std::vector<Colour> before = Filled({0.2f, 0.4f, 0.6f, 0.8f});
    const std::vector<Colour> whole = TheGpu().Draw(kSky, "SkyVS", "SkyPS", sky.bindings, before);
    ASSERT_FALSE(whole.empty());
    std::vector<Colour> cut = before;
    if (sky.rows.sky > 0) {
      cut = TheGpu().Draw(kSky, "SkyVS", "SkyPS", sky.bindings, cut, Blend::None, 0, sky.rows.sky);
    }
    if (sky.rows.sky < kHeight) {
      cut = TheGpu().Draw(kSky, "SkyVS", "SkyDarkPS", sky.bindings, cut, Blend::None, sky.rows.sky, kHeight);
    }
    int different = 0;
    for (std::size_t i = 0; i < whole.size(); ++i) {
      different += Difference(whole[i], cut[i]) > 0.0f ? 1 : 0;
    }
    EXPECT_EQ(different, 0) << "pitch " << pitch << ", sky in " << sky.rows.sky << " rows";
    if (pitch >= 0.3f) {
      EXPECT_LT(sky.rows.sky, kHeight) << "pitch " << pitch;
    }
  }
}

// Leaving out the places where the noise can't make a cloud changes no bit of the march, whatever share of the sky the
// clouds cover.
TEST(
  FrameChainShaderTests,
  CloudsWithoutTheirEmptyPlacesAreTheSame
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  constexpr int kAcross = (kWidth + 1) / 2;
  constexpr int kDown = (kHeight + 1) / 2;
  for (const float pitch : {-0.2f, 0.0f, 0.2f}) {
    Sky sky(pitch);
    const Buffer noise = CloudNoise(sky);
    sky.bindings.reads[3] = noise.read.Get();
    for (const float coverage : {0.0f, 0.3f, 0.45f, 0.8f, 1.0f}) {
      int different = 0;
      int cloudy = 0;
      for (int place = 0; place < 6; ++place) {
        std::vector<float>& c = sky.bindings.constants;
        c[35] = coverage;
        c[36] = 48.0f;
        c[40] = 3.7f * static_cast<float>(place);
        c[41] = 2.3f * static_cast<float>(place) + 1.0f;
        const auto clouds = [&](const float skip) {
          c[kSkipEmpty] = skip;
          const Buffer terms = TheGpu().MakeBuffer(16U, static_cast<std::size_t>(kAcross * kDown));
          Bindings march = sky.bindings;
          march.writes[0] = terms.write.Get();
          TheGpu().Dispatch(kSky, "CloudsHalfCS", march, kAcross, kDown);
          return TheGpu().Read<Colour>(terms);
        };
        const std::vector<Colour> every = clouds(0.0f);
        const std::vector<Colour> some = clouds(1.0f);
        ASSERT_EQ(every.size(), some.size());
        for (std::size_t i = 0; i < every.size(); ++i) {
          different += Difference(every[i], some[i]) != 0.0f ? 1 : 0;
          cloudy += every[i].a < 0.99f ? 1 : 0;
        }
      }
      EXPECT_EQ(different, 0) << "pitch " << pitch << ", coverage " << coverage;
      if (coverage >= 0.45f) {
        EXPECT_GT(cloudy, 500) << "pitch " << pitch << ", coverage " << coverage;
      }
    }
  }
}

// The blend up with samples shared by 2x2 pixels gives what reading all of them at every pixel gives.
TEST(
  FrameChainShaderTests,
  CloudsBlendedInQuadsAreTheSame
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  constexpr int kAcross = (kWidth + 1) / 2;
  constexpr int kDown = (kHeight + 1) / 2;
  const std::string shared = std::string(moho::kQuadShareShaderHelpers) + kSky + moho::kSkySimQuadsShaderSource;
  float worst = 0.0f;
  int cloudy = 0;
  for (const float pitch : {-0.2f, 0.0f, 0.2f}) {
    Sky sky(pitch);
    const Buffer noise = CloudNoise(sky);
    sky.bindings.reads[3] = noise.read.Get();
    sky.bindings.constants[16] = static_cast<float>(kLeft & ~1); // blocks start at even pixels
    sky.bindings.constants[17] = static_cast<float>(kTop & ~1);
    sky.bindings.constants[36] = 48.0f;
    ASSERT_TRUE(moho::QuadsShareSamples(kLeft & ~1, kTop & ~1, 2, 0, 0));
    const Buffer terms = TheGpu().MakeBuffer(16U, static_cast<std::size_t>(kAcross * kDown));
    Bindings march = sky.bindings;
    march.writes[0] = terms.write.Get();
    TheGpu().Dispatch(kSky, "CloudsHalfCS", march, kAcross, kDown);
    Bindings up = sky.bindings;
    up.reads[1] = terms.read.Get();
    const std::vector<Colour> before = Filled({0.2f, 0.4f, 0.6f, 0.8f});
    const std::vector<Colour> every = TheGpu().Draw(kSky, "SkyVS", "CloudsUpPS", up, before);
    const std::vector<Colour> some = TheGpu().Draw(shared, "SkyVS", "CloudsUpInQuadsPS", up, before);
    ASSERT_EQ(every.size(), some.size());
    for (std::size_t i = 0; i < every.size(); ++i) {
      // as blended: the colour counts by its opacity
      const float r = every[i].r * every[i].a - some[i].r * some[i].a;
      const float g = every[i].g * every[i].a - some[i].g * some[i].a;
      const float b = every[i].b * every[i].a - some[i].b * some[i].a;
      worst = std::max({worst, std::abs(r), std::abs(g), std::abs(b), std::abs(every[i].a - some[i].a)});
      cloudy += every[i].a != 0.8f ? 1 : 0;
    }
  }
  std::printf("clouds in quads: at most %.5f of 255 apart, %d cloudy pixels\n", worst * 255.0f, cloudy);
  EXPECT_GT(cloudy, 500);
  EXPECT_LT(worst, 0.4f / 255.0f); // a pixel at the edge of a cloud may be left out on one side: under 1/1000 cover
}

// The clouds marched and blended in their rows alone are the clouds of the whole view.
TEST(
  FrameChainShaderTests,
  TheCloudsShowOnlyInTheirRows
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  constexpr int kAcross = (kWidth + 1) / 2;
  constexpr int kDown = (kHeight + 1) / 2;
  for (const float pitch : {0.0f, 0.3f, 1.2f}) {
    Sky sky(pitch);
    const Colour untouched{-1.0f, -1.0f, -1.0f, -1.0f};
    const auto clouds = [&](const int samples, const int rows) {
      const Buffer terms = TheGpu().MakeBuffer(16U, static_cast<std::size_t>(kAcross * kDown));
      Bindings march = sky.bindings;
      march.writes[0] = terms.write.Get();
      TheGpu().Dispatch(kSky, "CloudsHalfCS", march, kAcross, samples);
      Bindings up = sky.bindings;
      up.reads[1] = terms.read.Get();
      return TheGpu().Draw(kSky, "SkyVS", "CloudsUpPS", up, Filled(untouched), Blend::None, 0, rows);
    };
    const std::vector<Colour> whole = clouds(kDown, kHeight);
    const std::vector<Colour> cut =
      sky.rows.clouds > 0 ? clouds(sky.rows.cloudSamples, sky.rows.clouds) : Filled(untouched);
    ASSERT_EQ(whole.size(), cut.size());
    int different = 0;
    int cloudy = 0;
    for (std::size_t i = 0; i < whole.size(); ++i) {
      different += Difference(whole[i], cut[i]) > 0.0f ? 1 : 0;
      cloudy += whole[i].a > 0.0f ? 1 : 0;
    }
    EXPECT_EQ(different, 0) << "pitch " << pitch << ", clouds in " << sky.rows.clouds << " rows";
    if (pitch < 0.5f) {
      EXPECT_GT(cloudy, 500) << "pitch " << pitch;
    } else {
      EXPECT_EQ(sky.rows.clouds, 0);
    }
  }
}

// The clouds' shadows without the places where no cloud can be are those of every place, over hills with things
// standing on them, from the heights the game's camera takes at 3840x2160.
TEST(
  FrameChainShaderTests,
  CloudShadowsWithoutTheEmptyAreTheSame
)
{
  using namespace DirectX;
  ASSERT_NE(TheGpu().device, nullptr);
  constexpr int kAcross = (kWidth + 1) / 2;
  constexpr int kDown = (kHeight + 1) / 2;
  Sky sky(0.5f);
  const Buffer noise = CloudNoise(sky);
  struct View
  {
    const char* name;
    float away;
    float pitch;
  };
  for (const View& view :
       {View{"close", 30.0f, 0.9f},
        View{"mid", 90.0f, 1.0f},
        View{"high", 300.0f, 1.3f},
        View{"far", 700.0f, 1.45f},
        View{"low", 90.0f, 0.2f}}) {
    int count = 0;
    int shaded = 0;
    for (int place = 0; place < 24; ++place) {
      // a piece of the 4K picture: its pixels are this many times narrower than the whole view
      const float rows = std::tan(0.5f) * 2.0f * kHeight / 2160.0f;
      const XMMATRIX projection = XMMatrixPerspectiveLH(rows * kWidth / kHeight, rows, 1.0f, 4000.0f);
      const XMVECTOR towards =
        XMVectorSet(0.4f * std::cos(view.pitch), -std::sin(view.pitch), 0.9f * std::cos(view.pitch), 0.0f);
      const XMMATRIX look = XMMatrixLookToLH(XMVectorZero(), towards, XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
      const XMMATRIX forward = XMMatrixMultiply(look, projection);
      const XMMATRIX inverse = XMMatrixInverse(nullptr, forward);
      const float height = view.away * std::sin(view.pitch);
      std::vector<float> depth(static_cast<std::size_t>(kTargetWidth * kTargetHeight), 1.0f);
      for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
          XMFLOAT3 ray{};
          XMStoreFloat3(
            &ray,
            XMVector3TransformCoord(
              XMVectorSet(
                (static_cast<float>(x) + 0.5f) / kWidth * 2.0f - 1.0f,
                1.0f - (static_cast<float>(y) + 0.5f) / kHeight * 2.0f,
                1.0f,
                1.0f
              ),
              inverse
            )
          );
          if (ray.y >= 0.0f) {
            continue;
          }
          float along = -height / ray.y;
          along *= 1.0f + 0.004f * std::sin(static_cast<float>(x) * 0.05f + static_cast<float>(y) * 0.08f);
          if ((x / 19 + y / 13) % 7 == 0) {
            along *= 1.0f - 1.5f / view.away; // something that stands a unit and a half nearer
          }
          XMFLOAT3 clip{};
          XMStoreFloat3(
            &clip, XMVector3TransformCoord(XMVectorSet(ray.x * along, ray.y * along, ray.z * along, 1.0f), forward)
          );
          depth[Place(x, y)] = clip.z;
        }
      }
      const auto depthRead = TheGpu().MakeTexture(DXGI_FORMAT_R32_FLOAT, sizeof(float), depth.data());
      Bindings bindings = sky.bindings;
      std::vector<float>& c = bindings.constants;
      std::vector<float> matrix;
      Append(matrix, inverse);
      std::copy(matrix.begin(), matrix.end(), c.begin());
      c[20] = 0.616f; // Seton's sun
      c[21] = 0.559f;
      c[22] = 0.555f;
      c[34] = 137.0f; // time, for the wind
      c[35] = 0.45f;
      c[36] = 48.0f;
      c[40] = 1.7f * static_cast<float>(place); // over another part of the clouds
      c[41] = 0.9f * static_cast<float>(place) + 3.0f;
      c[43] = 0.3f; // as dark as a cloud can be
      c[65] = 1.0f;
      bindings.reads[3] = noise.read.Get();
      bindings.reads[6] = depthRead.Get();
      const auto shadows = [&](const char* const entry) {
        const Buffer terms = TheGpu().MakeBuffer(16U, static_cast<std::size_t>(kAcross * kDown));
        Bindings march = bindings;
        march.writes[0] = terms.write.Get();
        TheGpu().Dispatch(kSky, entry, march, kAcross, kDown);
        return TheGpu().Read<Colour>(terms);
      };
      const std::vector<Colour> every = shadows("CloudShadowCS");
      bindings.constants[kSkipEmpty] = 1.0f;
      const std::vector<Colour> skips = shadows("CloudShadowCS");
      ASSERT_EQ(every.size(), skips.size());
      for (std::size_t i = 0; i < every.size(); ++i) {
        ASSERT_EQ(Difference(every[i], skips[i]), 0.0f) << view.name << ", sample " << i;
        ++count;
        shaded += every[i].r > 0.02f && every[i].r < 0.28f ? 1 : 0; // a cloud's edge
      }
    }
    EXPECT_GT(shaded, count / 50) << view.name;
  }
}

// --- the height fog -----------------------------------------------------------------------------------------------

namespace
{
  /** Height fog and haze over the terrain of MakeDepth, light and shade in patches, before a sky ring of `sky` if
   * given. */
  struct FogScene
  {
    static constexpr int kAcross = (kWidth + 1) / 2;
    static constexpr int kDown = (kHeight + 1) / 2;
    ComPtr<ID3D11ShaderResourceView> depthRead;
    Buffer field;
    Buffer sun;
    Buffer horizon;
    Bindings bindings;

    explicit FogScene(
      const Colour sunlight = {1.0f, 0.9f, 0.7f, 0.5f},
      const Colour ambient = {0.3f, 0.35f, 0.45f, 0.6f},
      const Colour* const sky = nullptr
    )
    {
      const Camera camera(0.35f);
      const std::vector<float> depth = MakeDepth(camera);
      depthRead = TheGpu().MakeTexture(DXGI_FORMAT_R32_FLOAT, sizeof(float), depth.data());
      const std::vector<std::uint32_t> heights(64U * 64U / 2U, 0U);
      field = TheGpu().MakeBuffer(4U, heights.size(), heights.data());
      std::vector<float> sunHeights(32U * 32U);
      for (std::size_t i = 0; i < sunHeights.size(); ++i) {
        sunHeights[i] = Noise(static_cast<std::uint32_t>(i)) * 12.0f; // light and shade in patches
      }
      sun = TheGpu().MakeBuffer(4U, sunHeights.size(), sunHeights.data());
      std::vector<Colour> ring(32U);
      for (std::size_t i = 0; i < ring.size(); ++i) {
        ring[i] = sky != nullptr ? *sky : Colour{0.5f + 0.5f * Noise(static_cast<std::uint32_t>(i)), 1.4f, 0.9f, 1.0f};
      }
      horizon = TheGpu().MakeBuffer(16U, ring.size(), ring.data());

      std::vector<float>& c = bindings.constants;
      Append(c, camera.inverse);
      Append(c, {kLeft, kTop, kWidth, kHeight});
      Append(c, {kAcross, kDown, 1.0f / kAcross, 1.0f / kDown});
      Append(c, {kEye[0], kEye[1], kEye[2], 600.0f});
      Append(c, {0.5f, 0.6f, 0.62f, 1.5f});
      Append(c, {sunlight.r, sunlight.g, sunlight.b, sunlight.a});
      Append(c, {ambient.r, ambient.g, ambient.b, ambient.a});
      Append(c, {0.01f, 1.0f, 12.0f, 40.0f});
      Append(c, {512.0f, 512.0f, 16.0f, 30.0f});
      Append(c, {32.0f, 32.0f, -1.0e9f, 16.0f});
      Append(c, {5.0f, 20.0f, 0.0f, 0.0f});
      Append(c, {0.0f, 0.0f, 0.0f, 0.0f});
      Append(c, {0.003f, 1.0f, 100.0f, 0.5f});
      Append(c, {0.6f, 0.7f, 0.8f, 64.0f});
      c.resize(c.size() + 256U, 0.0f);
    }

    /** The samples `compute` makes, `each` elements of `stride` bytes for one. */
    [[nodiscard]] Buffer Terms(
      const char* const compute,
      const std::uint32_t stride,
      const int each
    ) const
    {
      const Buffer terms = TheGpu().MakeBuffer(stride, static_cast<std::size_t>(kAcross * kDown * each));
      Bindings march = bindings;
      march.reads[1] = field.read.Get();
      march.reads[2] = sun.read.Get();
      march.reads[3] = horizon.read.Get();
      march.reads[6] = depthRead.Get();
      march.writes[0] = terms.write.Get();
      Buffer bounds;
      if (std::string(compute).find("Tiles") != std::string::npos) {
        bounds = Bounds();
        march.reads[0] = bounds.read.Get();
      }
      TheGpu().Dispatch(moho::kAtmosphereShaderSource, compute, march, kAcross, kDown);
      return terms;
    }

    /** The highest and the lowest sun height of each tile (ren_AtmosphereSunTiles). */
    [[nodiscard]] Buffer Bounds() const
    {
      const int across = (static_cast<int>(bindings.constants[48]) + 7) / 8;
      const int down = (static_cast<int>(bindings.constants[49]) + 7) / 8;
      const Buffer bounds = TheGpu().MakeBuffer(8U, static_cast<std::size_t>(across * down));
      Bindings bake = bindings;
      bake.reads[2] = sun.read.Get();
      bake.writes[1] = bounds.write.Get();
      TheGpu().Dispatch(moho::kAtmosphereShaderSource, "SunBoundsCS", bake, across, down);
      return bounds;
    }

    /** The blend `pixel` of `terms`, with the view at (`left`, `top`) of the target. */
    [[nodiscard]] std::vector<Colour> Blended(
      const Buffer& terms,
      const char* const pixel,
      const int left = kLeft,
      const int top = kTop
    ) const
    {
      Bindings blend = bindings;
      blend.reads[0] = terms.read.Get();
      blend.left = left;
      blend.top = top;
      blend.constants[16] = static_cast<float>(left); // ViewRect, after the matrix
      blend.constants[17] = static_cast<float>(top);
      const std::string source =
        std::string(moho::kQuadShareShaderHelpers) + moho::kAtmosphereShaderSource + moho::kAtmosphereQuadsShaderSource;
      return TheGpu().Draw(source, "AtmosphereCompositeVS", pixel, blend, Filled({0.0f, 0.0f, 0.0f, 0.0f}));
    }
  };

  /** What a blend adds to the picture and takes from it. */
  [[nodiscard]] Colour Added(
    const Colour& v
  )
  {
    return {v.r * v.a, v.g * v.a, v.b * v.a, v.a};
  }
} // namespace

// Fog and haze from the packed samples are those from the wide ones, to well under a step of an 8-bit picture.
TEST(
  FrameChainShaderTests,
  PackedFogIsTheSameFog
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  const FogScene fog;
  const std::vector<Colour> wide = fog.Blended(fog.Terms("AtmosphereCS", 16U, 2), "AtmosphereCompositePS");
  const std::vector<Colour> packed =
    fog.Blended(fog.Terms("AtmospherePackedCS", 12U, 1), "AtmosphereCompositePackedPS");
  ASSERT_EQ(wide.size(), packed.size());
  ASSERT_FALSE(wide.empty());
  float worst = 0.0f;
  int foggy = 0;
  for (std::size_t i = 0; i < wide.size(); ++i) {
    worst = std::max(worst, Difference(Added(wide[i]), Added(packed[i])));
    foggy += wide[i].a > 0.05f ? 1 : 0;
  }
  EXPECT_GT(foggy, kWidth * kHeight / 4);
  EXPECT_LT(worst, 0.25f / 255.0f);
}

// The samples read once for four pixels give the fog that every pixel gathers alone, up to the rounding of the sums.
TEST(
  FrameChainShaderTests,
  FogInQuadsIsTheSameFog
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  constexpr int kEven[2] = {kLeft + 1, kTop + 1};
  ASSERT_TRUE(moho::QuadsShareSamples(kEven[0], kEven[1], 2, 0, 0));
  const FogScene fog;
  const Buffer terms = fog.Terms("AtmosphereCS", 16U, 2);
  const std::vector<Colour> alone = fog.Blended(terms, "AtmosphereCompositePS", kEven[0], kEven[1]);
  const std::vector<Colour> shared = fog.Blended(terms, "AtmosphereCompositeInQuadsPS", kEven[0], kEven[1]);
  ASSERT_EQ(alone.size(), shared.size());
  ASSERT_FALSE(alone.empty());
  float worst = 0.0f;
  int foggy = 0;
  float least = 1.0f;
  float most = 0.0f;
  for (std::size_t i = 0; i < alone.size(); ++i) {
    worst = std::max(worst, Difference(Added(alone[i]), Added(shared[i])));
    foggy += alone[i].a > 0.05f ? 1 : 0;
    if (alone[i].a > 0.05f) {
      least = std::min(least, alone[i].r * alone[i].a);
      most = std::max(most, alone[i].r * alone[i].a);
    }
  }
  std::printf("fog in quads: at most %.8f apart, light from %.3f to %.3f\n", worst, least, most);
  EXPECT_GT(foggy, kWidth * kHeight / 4);
  EXPECT_GT(most - least, 0.05f);
  EXPECT_LT(worst, 1.0e-5f);
}

// Packed samples shared by the four pixels of a block: the fog of packed samples that every pixel gathers alone, up to
// the rounding of the sums, and that of the wide samples to well under a step of an 8-bit picture.
TEST(
  FrameChainShaderTests,
  PackedFogInQuadsIsTheSameFog
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  const FogScene fog;
  const Buffer terms = fog.Terms("AtmospherePackedCS", 12U, 1);
  const auto blended = [&](const Buffer& from, const char* const pixel) {
    return fog.Blended(from, pixel, kLeft + 1, kTop + 1);
  };
  const std::vector<Colour> shared = blended(terms, "AtmosphereCompositePackedInQuadsPS");
  const std::vector<Colour> alone = blended(terms, "AtmosphereCompositePackedPS");
  const std::vector<Colour> wide = blended(fog.Terms("AtmosphereCS", 16U, 2), "AtmosphereCompositePS");
  ASSERT_FALSE(shared.empty());
  ASSERT_EQ(alone.size(), shared.size());
  ASSERT_EQ(wide.size(), shared.size());
  float sharing = 0.0f;
  float packing = 0.0f;
  int foggy = 0;
  for (std::size_t i = 0; i < shared.size(); ++i) {
    sharing = std::max(sharing, Difference(Added(alone[i]), Added(shared[i])));
    packing = std::max(packing, Difference(Added(wide[i]), Added(shared[i])));
    foggy += wide[i].a > 0.05f ? 1 : 0;
  }
  std::printf("packed fog in quads: %.4f of 255 from alone, %.4f of 255 from wide\n", sharing * 255, packing * 255);
  EXPECT_GT(foggy, kWidth * kHeight / 4);
  EXPECT_LT(sharing, 1.0e-5f);
  EXPECT_LT(packing, 0.25f / 255.0f);
}

// Sun heights looked up only where the tiles' highest and lowest leave a step open give the same samples, bit for bit:
// for patches of light and shade, for hills, on a map whose last tiles are cut, and with the sun down.
TEST(
  FrameChainShaderTests,
  FogByTilesIsTheSameFog
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  struct Case
  {
    const char* name;
    float hills;    // height of smooth hills in place of the patches, 0: the patches
    float cells[2]; // of the sun-height grid
    float added;    // to every sun height
  };
  for (const Case& test :
       {Case{"patches", 0.0f, {32.0f, 32.0f}, 0.0f},
        Case{"hills", 18.0f, {32.0f, 32.0f}, 0.0f},
        Case{"cut tiles", 18.0f, {30.0f, 27.0f}, 0.0f},
        Case{"sun down", 0.0f, {32.0f, 32.0f}, 1.0e6f}}) {
    FogScene fog;
    std::vector<float> heights(32U * 32U);
    for (std::size_t i = 0; i < heights.size(); ++i) {
      const auto x = static_cast<float>(i % static_cast<std::size_t>(test.cells[0]));
      const auto z = static_cast<float>(i / static_cast<std::size_t>(test.cells[0]));
      heights[i] = test.added +
        (test.hills > 0.0f ? test.hills * (0.5f + 0.5f * std::sin(x * 0.31f) * std::cos(z * 0.23f))
                           : Noise(static_cast<std::uint32_t>(i)) * 12.0f);
    }
    fog.sun = TheGpu().MakeBuffer(4U, heights.size(), heights.data());
    fog.bindings.constants[48] = test.cells[0];
    fog.bindings.constants[49] = test.cells[1];
    for (const auto& [plain, tiled, stride, each] :
         {std::tuple{"AtmosphereCS", "AtmosphereTilesCS", 16U, 2},
          std::tuple{"AtmospherePackedCS", "AtmospherePackedTilesCS", 12U, 1}}) {
      const auto every = TheGpu().Read<std::uint32_t>(fog.Terms(plain, stride, each));
      const auto byTiles = TheGpu().Read<std::uint32_t>(fog.Terms(tiled, stride, each));
      ASSERT_EQ(every.size(), byTiles.size());
      int different = 0;
      for (std::size_t i = 0; i < every.size(); ++i) {
        different += every[i] != byTiles[i] ? 1 : 0;
      }
      EXPECT_EQ(different, 0) << test.name << ", " << tiled;
    }
    // the sun's part shows: without it the samples are others
    const auto lit = TheGpu().Read<std::uint32_t>(fog.Terms("AtmosphereCS", 16U, 2));
    fog.bindings.constants[31] = 0.0f;
    const auto dark = TheGpu().Read<std::uint32_t>(fog.Terms("AtmosphereCS", 16U, 2));
    EXPECT_EQ(lit == dark, test.added > 0.0f) << test.name;
  }
}

// Where the pass is left out as empty, drawing it changes no pixel; just inside either limit it still shows.
TEST(
  FrameChainShaderTests,
  FogLeftOutIsEmpty
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  const auto touched = [](const float hazeMost, const float start, const float top, const float reach) {
    FogScene fog;
    std::vector<float>& c = fog.bindings.constants;
    c[63] = hazeMost;
    c[52] = start;
    c[43] = top;
    c[27] = reach;
    int pixels = 0;
    for (const Colour& v : fog.Blended(fog.Terms("AtmosphereCS", 16U, 2), "AtmosphereCompositePS")) {
      pixels += Difference(v, {0.0f, 0.0f, 0.0f, 0.0f}) > 0.0f ? 1 : 0;
    }
    return std::pair{pixels, moho::AtmosphereShows(c[60], hazeMost, start, kEye[1], top, reach)};
  };
  EXPECT_EQ(touched(0.0f, 100.0f, 40.0f, 100.0f), (std::pair{0, false}));        // the clear zone is all it reaches
  EXPECT_EQ(touched(0.0f, 5.0f, kEye[1] - 30.0f, 30.0f), (std::pair{0, false})); // the layer lies too deep
  for (const auto& [pixels, shows] : {touched(0.0f, 5.0f, 40.0f, 100.0f), touched(0.5f, 100.0f, 40.0f, 100.0f)}) {
    EXPECT_GT(pixels, 100);
    EXPECT_TRUE(shows);
  }
}

// Whatever way the view looks past a low sun, fog in an HDR view is no brighter than the sky at its horizon, and the
// sun's colour stays in it. Without HDR it is lit as before: over that sky, up to the composite's limit of white.
TEST(
  FrameChainShaderTests,
  FogStaysUnderTheSky
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  const Colour sky{0.7f, 0.65f, 0.5f, 1.0f};
  for (const char* const pixel : {"AtmosphereCompositePS", "AtmosphereCompositeInQuadsPS"}) {
    float brightest = 0.0f;
    float withoutHdr = 0.0f;
    float warmest = 0.0f;
    int atSky = 0;
    for (int turn = 0; turn < 8; ++turn) {
      FogScene scene({1.0f, 0.8f, 0.5f, 0.4f}, {0.3f, 0.35f, 0.45f, 0.6f}, &sky);
      const float angle = static_cast<float>(turn) * 0.7853982f;
      std::vector<float>& c = scene.bindings.constants;
      c[28] = std::cos(angle) * 0.96f;
      c[29] = 0.28f;
      c[30] = std::sin(angle) * 0.96f;
      c[60] = 0.0f; // the fog alone, without the distance haze
      for (const Colour& v : scene.Blended(scene.Terms("AtmosphereCS", 16U, 2), pixel, kLeft + 1, kTop + 1)) {
        if (v.a > 0.05f) {
          brightest = std::max({brightest, v.r, v.g, v.b});
          if (v.r > 0.99f * sky.r) {
            ++atSky;
            EXPECT_GT(v.r, v.g);
            EXPECT_GT(v.g, v.b);
            warmest = std::max(warmest, v.r / v.b);
          }
        }
      }
      c[67] = 1.0f;
      for (const Colour& v : scene.Blended(scene.Terms("AtmosphereCS", 16U, 2), pixel, kLeft + 1, kTop + 1)) {
        withoutHdr = v.a > 0.05f ? std::max(withoutHdr, v.r) : withoutHdr;
      }
    }
    EXPECT_LE(brightest, sky.r + 0.001f) << pixel;
    EXPECT_GT(atSky, 100) << pixel;
    EXPECT_GT(warmest, 1.4f) << pixel; // the sun is 2, the light of the shade 0.67
    EXPECT_GT(withoutHdr, 0.99f) << pixel;
  }
}

// Before a night sky fog darkens what is behind it no more than fog of that sky's own colour would, to under a step of
// an 8-bit picture: blue light held to the brightest channel of the sky is a little darker than the sky.
TEST(
  FrameChainShaderTests,
  FogAtNightIsNoDarkerThanTheSky
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  const Colour sky{0.02f, 0.02f, 0.03f, 1.0f};
  const auto brightness = [](const Colour& v) {
    return 0.2126f * v.r + 0.7152f * v.g + 0.0722f * v.b;
  };
  for (const Colour& ambient : {Colour{0.03f, 0.035f, 0.05f, 0.6f}, Colour{0.06f, 0.08f, 0.14f, 0.6f}}) {
    for (const float moon : {0.0f, 0.1f}) {
      FogScene scene({moon, moon, 1.3f * moon, 0.4f}, ambient, &sky);
      scene.bindings.constants[60] = 0.0f;
      float most = 0.0f;
      float darkest = 0.0f;
      for (const Colour& v : scene.Blended(scene.Terms("AtmosphereCS", 16U, 2), "AtmosphereCompositePS")) {
        if (v.a > 0.05f) {
          most = std::max(most, v.a);
          darkest = std::max(darkest, (brightness(sky) - brightness(v)) * v.a);
        }
      }
      std::printf(
        "night fog: covers up to %.2f, at most %.5f under fog of the sky's colour (%.5f)\n",
        most,
        darkest,
        brightness(sky)
      );
      EXPECT_GT(most, 0.3f);
      EXPECT_LT(darkest, 1.0f / 255.0f);
    }
  }
}

// --- the lights on the ground -------------------------------------------------------------------------------------

namespace
{
  /** As the ground of a map lights itself. */
  constexpr const char* kGroundOver = "c = DynLightsOver(c, own, light, own * dynGroundBright.yzw);";

  /** Grey ground of `own` colour that shows `lit`, under a warm light of each strength, drawn by the lines `over`. */
  [[nodiscard]] std::vector<Colour> LitGround(
    const float own,
    const float lit,
    const std::vector<float>& strengths,
    const float noon,
    const std::string& over = kGroundOver,
    const std::vector<float>& more = {}
  )
  {
    std::vector<Colour> points;
    for (const float strength : strengths) {
      points.push_back({own, lit, strength, 0.0f});
    }
    points.resize(64U, Colour{own, lit, 0.0f, 0.0f});
    const Buffer in = TheGpu().MakeBuffer(16U, points.size(), points.data());
    const Buffer out = TheGpu().MakeBuffer(16U, points.size());
    const std::string source = std::string(moho::lights::kGroundOverSource) + SCFA_WEATHER_SNOW_DISPLAY_HLSL + R"hlsl(
StructuredBuffer<float4> Points : register(t0);
RWStructuredBuffer<float4> Lit : register(u0);
float4 WeatherSnowParams;
float3 DynLightTerrainFew(float3 p, float3 n) { return p; }
float3 Over(float3 c, float3 own, float3 light)
{
    const float cavity = 1.0;
    const float3 p = light;
    const float3 n = 0.0;
    )hlsl" +
      over + R"hlsl(
    return c;
}
[numthreads(8, 8, 1)]
void GroundCS(uint3 id : SV_DispatchThreadID)
{
    const float4 at = Points[id.y * 8 + id.x];
    Lit[id.y * 8 + id.x] = float4(Over(at.yyy, at.xxx, at.z * float3(1.0, 0.6, 0.3)), 1.0);
}
)hlsl";
    Bindings bindings;
    bindings.constants = {2.0f, 0.7f, 1.6f, 0.8f, 1.0f / 0.49f, noon, noon, noon};
    bindings.constants.insert(bindings.constants.end(), more.begin(), more.end());
    bindings.reads[0] = in.read.Get();
    bindings.writes[0] = out.write.Get();
    TheGpu().Dispatch(source, "GroundCS", bindings, 8, 8);
    std::vector<Colour> result = TheGpu().Read<Colour>(out);
    result.resize(strengths.size());
    return result;
  }
} // namespace

// A light takes dark ground up to its look at noon, more the stronger it is, and goes no further; bright ground a
// little over half way only, still falling off from the light's middle and in a softer colour. By day it adds what it
// always did, so sand in the sun stays sand.
TEST(
  FrameChainShaderTests,
  LightsShowTheGroundAtNightAsByDay
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  struct Ground
  {
    float own;
    float limit;   // of its look at noon, which is its own colour times 1.4
    float falloff; // how bright it may be beside the middle of a flash, against the middle
    float green;   // of the light's red there; the light itself has 0.6
  };
  const std::vector<float> strengths{0.0f, 0.05f, 0.2f, 0.6f, 2.0f, 50.0f};
  for (const Ground& ground : {Ground{0.25f, 0.92f, 1.0f, 0.62f}, Ground{0.43f, 0.63f, 0.93f, 0.71f}}) { // grass, sand
    const float noon = 1.4f * ground.own;
    const float most = ground.limit * noon;
    const std::vector<Colour> night = LitGround(ground.own, 0.06f, strengths, 1.4f);
    const std::vector<Colour> held = LitGround(ground.own, 0.06f, strengths, 0.0f);
    ASSERT_EQ(night.size(), strengths.size());
    EXPECT_FLOAT_EQ(night[0].r, 0.06f);
    for (std::size_t i = 1; i < night.size(); ++i) {
      EXPECT_GT(night[i].r, night[i - 1].r);
      EXPECT_LE(night[i].r, 1.01f * most);
      EXPECT_NEAR((night[i].g - 0.06f) / (night[i].r - 0.06f), ground.green, 0.02f);
    }
    EXPECT_LT(night[1].r, 0.4f * most); // a faint light: the ground stays night
    EXPECT_GT(night[1].r, held[1].r);
    EXPECT_GT(night[2].r, 0.45f * most); // a light in the middle of a fight
    EXPECT_GT(night[5].r, 0.95f * most); // a flash
    EXPECT_LE(night[4].r, ground.falloff * night[5].r);
    EXPECT_LT(held.back().r, 0.23f); // what the dark ground's own brightness allows
  }
  const std::vector<Colour> sand = LitGround(0.6f, 0.84f, strengths, 0.0f);
  const std::vector<Colour> sandNoon = LitGround(0.6f, 0.84f, strengths, 1.4f);
  for (std::size_t i = 0; i < sand.size(); ++i) {
    EXPECT_FLOAT_EQ(sand[i].r, sandNoon[i].r);
  }
  // through dusk, as the night's share of that look grows, nothing jumps
  for (const float own : {0.25f, 0.43f, 0.9f}) {
    float last = 0.0f;
    for (int step = 0; step <= 40; ++step) {
      const float share = static_cast<float>(step) / 40.0f;
      const std::vector<Colour> dusk = LitGround(own, 1.4f * own * (1.0f - 0.8f * share), {0.4f}, 1.4f * share);
      EXPECT_TRUE(step == 0 || std::abs(dusk[0].r - last) < 0.05f) << own << " " << share;
      last = dusk[0].r;
    }
  }
}

// Snow by night: a light takes it a little over half way up to the look the snow pass gives it at noon. The lines are
// the snow pass's own.
TEST(
  FrameChainShaderTests,
  LightsShowSnowAtNightWellBelowNoon
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  const std::string_view source(moho::kWeatherSnowSource);
  const std::size_t from = source.find("#ifdef SCFA_DYN_LIGHTS_TERRAIN");
  ASSERT_NE(from, std::string_view::npos);
  const std::size_t to = source.find("#endif", from);
  const std::string over =
    "\n#define SCFA_DYN_LIGHTS_TERRAIN 1\n" + std::string(source.substr(from, to - from)) + "#endif\n";
  const std::vector<float> strengths{0.0f, 0.05f, 0.6f, 50.0f};
  for (const float curve : {0.0f, 1100.0f, 2100.7f}) { // no HDR curve, the filmic one, the roll-off
    const std::vector<float> more{0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, curve};
    const std::array<float, 3> noon = moho::WeatherSnowDisplay({0.9f, 0.92f, 0.95f}, curve);
    const float shown = 0.57f * std::max({noon[0], noon[1], noon[2]}); // the room goes by the brightest colour
    const std::vector<Colour> night = LitGround(0.0f, 0.06f, strengths, 1.31f, over, more);
    EXPECT_FLOAT_EQ(night[0].r, 0.06f);
    EXPECT_LT(night[1].r, 0.4f * shown);
    EXPECT_GT(night[2].r, 0.6f * shown);
    EXPECT_LT(night[2].r, 0.9f * shown);
    EXPECT_LE(night[3].r, shown + 0.001f) << curve;
    EXPECT_NEAR((night[3].g - 0.06f) / (night[3].r - 0.06f), 0.715f, 0.01f);
    // by day, and with ren_DynLightsNight 0, as it always was
    const std::vector<Colour> held = LitGround(0.0f, 0.06f, strengths, 0.0f, over, more);
    EXPECT_LT(held[3].r, 0.23f);
    EXPECT_GT(night[3].r, 2.0f * held[3].r);
    EXPECT_NEAR((held[3].g - 0.06f) / (held[3].r - 0.06f), 0.613f, 0.01f);
  }
}

// A composite that does not hand its own colour out, under modern lighting: that lighting adds the map's light up in
// linear light, so by night the division by the classic sum gives a colour several times too bright.
TEST(
  FrameChainShaderTests,
  LightsShowAModernCompositeAtNightAsByDay
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  constexpr float kNoonSum = 1.4f; // the classic sums, by noon and by night
  const auto picture = [](const float own, const float light) {
    return std::pow(std::pow(own, 2.2f) * light, 1.0f / 2.2f);
  };
  const std::string over = "const float3 mine = DynLightsOwnColour(c, own); "
                           "c = DynLightsOver(c, mine, light, mine * dynGroundBright.yzw);";
  const std::vector<float> strengths{0.0f, 0.6f, 50.0f};
  const float noon = picture(0.35f, 2.0f);
  const float dark = picture(0.35f, 0.02f);
  const float back = noon / (dark * kNoonSum);
  const std::vector<Colour> night = LitGround(0.1f, dark, strengths, kNoonSum, over, {back, back, back, 1.0f});
  EXPECT_FLOAT_EQ(night[0].r, dark);
  EXPECT_GT(night[1].r, 0.45f * noon);
  EXPECT_LE(night[2].r, noon + 0.001f);
  // by day the division stays as it is
  const std::vector<Colour> day = LitGround(1.2f, noon, strengths, 0.0f, over, {0.0f, 0.0f, 0.0f, 0.0f});
  const std::vector<Colour> plain = LitGround(noon / 1.2f, noon, strengths, 0.0f);
  for (std::size_t i = 0; i < day.size(); ++i) {
    EXPECT_NEAR(day[i].r, plain[i].r, 1.0e-5f);
  }
}

// --- the interface in an HDR frame -------------------------------------------------------------------------------

// Marked and cut in a rectangle round what changed, over a mask filled with "nothing changed", mask and frame are those
// of the whole view.
TEST(
  FrameChainShaderTests,
  TheInterfaceMarkedInItsRectangleIsMarkedTheSame
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  const std::string source = moho::kHdrShaderSource;
  constexpr int kFrom[2] = {31, 17};
  constexpr int kTo[2] = {160, 90};
  std::vector<Colour> frame = Filled({});
  for (std::size_t i = 0; i < frame.size(); ++i) {
    // whole steps of 1/255, up to 3: the copy in 8 bits then holds what it is compared with
    const auto level = [&](const std::uint32_t seed, const float most) {
      return std::floor(Noise(static_cast<std::uint32_t>(i) + seed) * most * 255.0f) / 255.0f;
    };
    frame[i] = {level(0U, 3.0f), level(7919U, 1.4f), level(104729U, 1.0f), 1.0f};
  }
  const std::vector<Colour> before = Rounded(frame);
  int changed = 0;
  for (int y = kFrom[1]; y < kTo[1]; ++y) {
    for (int x = kFrom[0]; x < kTo[0]; ++x) {
      if ((x + y) % 4 == 0 || y == kFrom[1] || x == kTo[0] - 1) {
        frame[Place(x, y)].g += 0.3f;
        ++changed;
      }
    }
  }
  const ComPtr<ID3D11ShaderResourceView> frameRead =
    TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), frame.data());
  const ComPtr<ID3D11ShaderResourceView> beforeRead =
    TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), before.data());
  Bindings compare;
  compare.constants.assign(8U, 0.0f);
  compare.reads[4] = frameRead.Get();
  compare.reads[5] = beforeRead.Get();
  const std::vector<Colour> clear = Filled({0.0f, 1.0f, 1.0f, 1.0f}); // HdrRenderer::EndInterface's
  const std::vector<Colour> whole = TheGpu().Draw(source, "HdrVS", "HdrMaskPS", compare, clear);
  const std::vector<Colour> part =
    TheGpu().Draw(source, "HdrVS", "HdrMaskPS", compare, clear, Blend::None, kFrom[1], kTo[1], kFrom[0], kTo[0]);
  ASSERT_EQ(whole.size(), frame.size());
  ASSERT_EQ(part.size(), frame.size());

  const auto cut = [&](const std::vector<Colour>& mask, const bool all) {
    const ComPtr<ID3D11ShaderResourceView> maskRead =
      TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), mask.data());
    Bindings bindings;
    bindings.constants.assign(8U, 0.0f);
    bindings.reads[4] = maskRead.Get();
    return all
      ? TheGpu().Draw(source, "HdrVS", "HdrClampDarkenPS", bindings, frame, Blend::Darken)
      : TheGpu().Draw(
          source, "HdrVS", "HdrClampDarkenPS", bindings, frame, Blend::Darken, kFrom[1], kTo[1], kFrom[0], kTo[0]
        );
  };
  const std::vector<Colour> wholeCut = cut(whole, true);
  const std::vector<Colour> partCut = cut(part, false);
  int marked = 0;
  int different = 0;
  for (std::size_t i = 0; i < frame.size(); ++i) {
    marked += whole[i].r > 0.0f ? 1 : 0;
    different += Difference(whole[i], part[i]) > 0.0f || Difference(wholeCut[i], partCut[i]) > 0.0f ? 1 : 0;
  }
  EXPECT_GT(marked, changed / 2);
  EXPECT_LE(marked, changed);
  EXPECT_EQ(different, 0);
}

// Darkening cuts the pixels that multiplying cuts, to 1 where that gave up to 1/255 less, and leaves the others alone.
TEST(
  FrameChainShaderTests,
  DarkeningCutsWhatMultiplyingDid
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  const std::string source = moho::kHdrShaderSource;
  std::vector<Colour> frame = Filled({});
  std::vector<Colour> mask = frame;
  for (std::size_t i = 0; i < frame.size(); ++i) {
    const auto at = static_cast<std::uint32_t>(i);
    frame[i] = {Noise(at) * 3.0f, Noise(at + 7919U) * 1.4f, Noise(at + 104729U), Noise(at + 5U)};
    const bool marked = i % 3U == 0U;
    const auto cut = [marked](const float v) {
      return marked ? std::floor(255.0f / std::max(v, 1.0f)) / 255.0f : 1.0f;
    };
    mask[i] = {marked ? 0.5f : 0.0f, cut(frame[i].r), cut(frame[i].g), cut(frame[i].b)};
  }
  const ComPtr<ID3D11ShaderResourceView> frameRead =
    TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), frame.data());
  const ComPtr<ID3D11ShaderResourceView> maskRead =
    TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), mask.data());
  Bindings maskOnly;
  maskOnly.constants.assign(8U, 0.0f);
  maskOnly.reads[4] = maskRead.Get();
  Bindings both = maskOnly;
  both.reads[4] = frameRead.Get();
  both.reads[5] = maskRead.Get();

  const std::vector<Colour> pictures[2][2] = {
    {TheGpu().Draw(source, "HdrVS", "HdrClampPS", maskOnly, frame, Blend::Multiply),
     TheGpu().Draw(source, "HdrVS", "HdrClampDarkenPS", maskOnly, frame, Blend::Darken)},
    {TheGpu().Draw(source, "HdrVS", "HdrRecutPS", both, frame, Blend::Multiply),
     TheGpu().Draw(source, "HdrVS", "HdrRecutDarkenPS", maskOnly, frame, Blend::Darken)},
  };
  for (const auto& pair : pictures) {
    ASSERT_EQ(pair[0].size(), frame.size());
    ASSERT_EQ(pair[1].size(), frame.size());
    int wrong = 0;
    float below = 0.0f;
    for (int y = 0; y < kHeight; ++y) {
      for (int x = 0; x < kWidth; ++x) {
        const std::size_t i = Place(x, y);
        const Colour& was = frame[i];
        const bool marked = mask[i].r > 0.0f;
        const Colour want =
          marked ? Colour{std::min(was.r, 1.0f), std::min(was.g, 1.0f), std::min(was.b, 1.0f), was.a} : was;
        wrong += Difference(pair[1][i], want) > 0.0f ? 1 : 0;
        wrong += !marked && Difference(pair[0][i], want) > 0.0f ? 1 : 0;
        for (const float d : {want.r - pair[0][i].r, want.g - pair[0][i].g, want.b - pair[0][i].b}) {
          below = std::max(below, std::abs(d));
        }
      }
    }
    EXPECT_EQ(wrong, 0);
    // The factor is rounded down to 1/255, and the light it is multiplied with reaches 3 here.
    EXPECT_LT(below, 3.0f / 255.0f);
  }
}

// --- the finished picture -----------------------------------------------------------------------------------------

// FXAA straight into the frame copy and sharpening from there: the picture and the glow amount are those of the two
// passes that each read a copy of the window.
TEST(
  FrameChainShaderTests,
  FxaaIntoTheFrameCopyIsFxaaIntoTheWindow
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  const std::vector<Colour> window = Rounded(MakePicture(5U));
  const auto read = [](const std::vector<Colour>& picture) {
    return TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), picture.data());
  };
  const std::string fxaa = moho::kFxaaShaderSource;
  const std::string post = moho::kPostShaderSource;
  Bindings smooth;
  Append(smooth.constants, {1.0f / kTargetWidth, 1.0f / kTargetHeight, kTargetWidth, kTargetHeight});
  const ComPtr<ID3D11ShaderResourceView> windowRead = read(window);
  smooth.reads[4] = windowRead.Get();
  // The copy of an earlier frame lies under the new one: nothing of it may stay.
  const std::vector<Colour> copy = TheGpu().Draw(fxaa, "FxaaVS", "FxaaPS", smooth, Filled({1.0f, 0.0f, 1.0f, 0.9f}));
  std::vector<Colour> smoothed = TheGpu().Draw(fxaa, "FxaaVS", "FxaaPS", smooth, window);
  ASSERT_EQ(copy.size(), window.size());
  ASSERT_EQ(smoothed.size(), window.size());
  float changed = 0.0f;
  for (int y = 0; y < kHeight; ++y) {
    for (int x = 0; x < kWidth; ++x) {
      const std::size_t i = Place(x, y);
      EXPECT_EQ(copy[i].a, window[i].a) << x << " " << y;
      changed = std::max(changed, Difference(smoothed[i], window[i]));
      smoothed[i].a = window[i].a; // the pass into the window writes colour only
    }
  }
  EXPECT_GT(changed, 4.0f / 255.0f); // there was something to smooth

  Bindings sharpen;
  Append(sharpen.constants, {1.0f / kTargetWidth, 1.0f / kTargetHeight, kTargetWidth, kTargetHeight});
  Append(sharpen.constants, {0.5f, 0.25f, 0.15f, 0.0f});
  Append(
    sharpen.constants,
    {(kLeft + 0.5f) / kTargetWidth,
     (kTop + 0.5f) / kTargetHeight,
     (kLeft + kWidth - 0.5f) / kTargetWidth,
     (kTop + kHeight - 0.5f) / kTargetHeight}
  );
  const ComPtr<ID3D11ShaderResourceView> smoothedRead = read(smoothed);
  sharpen.reads[4] = smoothedRead.Get();
  const std::vector<Colour> want = TheGpu().Draw(post, "PostVS", "PostPS", sharpen, smoothed);
  const ComPtr<ID3D11ShaderResourceView> copyRead = read(copy);
  sharpen.reads[4] = copyRead.Get();
  const std::vector<Colour> got =
    TheGpu().Draw("#define POST_DIRECT 1\n" + post, "PostVS", "PostPS", sharpen, smoothed);
  ASSERT_EQ(want.size(), window.size());
  ASSERT_EQ(got.size(), window.size());
  for (int y = 1; y < kHeight - 1; ++y) { // at the view's edge the window has other neighbours beside it
    for (int x = 1; x < kWidth - 1; ++x) {
      const std::size_t i = Place(x, y);
      Colour old = want[i];
      old.a = window[i].a;
      EXPECT_LT(Difference(got[i], old), 0.1f / 255.0f) << x << " " << y;
    }
  }
}

// Sharpening and grading of a copy that holds the picture inside the view only: the same picture as from a copy of the
// window, the glow amount beside it, and nothing read from beside the view.
TEST(
  FrameChainShaderTests,
  SharpeningTheFrameCopyIsSharpeningTheWindow
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  const std::vector<Colour> window = Rounded(MakePicture(3U));
  const auto insideOnly = [&window](const Colour& beside) {
    std::vector<Colour> copy = Filled(beside);
    for (int y = 0; y < kHeight; ++y) {
      for (int x = 0; x < kWidth; ++x) {
        copy[Place(x, y)] = window[Place(x, y)];
      }
    }
    return copy;
  };
  const std::vector<Colour> inside = insideOnly({1.0f, 0.0f, 1.0f, 0.5f});
  const std::vector<Colour> other = insideOnly({0.0f, 1.0f, 0.3f, 0.1f});
  const ComPtr<ID3D11ShaderResourceView> windowRead =
    TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), window.data());
  const ComPtr<ID3D11ShaderResourceView> insideRead =
    TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), inside.data());
  const ComPtr<ID3D11ShaderResourceView> otherRead =
    TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), other.data());
  const std::vector<Colour> before = Filled({0.0f, 0.0f, 0.0f, 0.0f});
  for (const float film : {0.0f, 0.85f}) {
    Bindings bindings;
    Append(bindings.constants, {1.0f / kTargetWidth, 1.0f / kTargetHeight, kTargetWidth, kTargetHeight});
    Append(bindings.constants, {0.5f, film > 0.0f ? -0.25f : 0.25f, 0.15f, film});
    Append(
      bindings.constants,
      {(kLeft + 0.5f) / kTargetWidth,
       (kTop + 0.5f) / kTargetHeight,
       (kLeft + kWidth - 0.5f) / kTargetWidth,
       (kTop + kHeight - 0.5f) / kTargetHeight}
    );
    const std::string source = moho::kPostShaderSource;
    bindings.reads[4] = windowRead.Get();
    const std::vector<Colour> want = TheGpu().Draw(source, "PostVS", "PostPS", bindings, before);
    bindings.reads[4] = insideRead.Get();
    const std::string direct = "#define POST_DIRECT 1\n" + source;
    const std::vector<Colour> got = TheGpu().Draw(direct, "PostVS", "PostPS", bindings, before);
    bindings.reads[4] = otherRead.Get();
    const std::vector<Colour> again = TheGpu().Draw(direct, "PostVS", "PostPS", bindings, before);
    ASSERT_EQ(again.size(), want.size());
    ASSERT_EQ(got.size(), want.size());
    ASSERT_FALSE(got.empty());
    float worst = 0.0f;
    float worstGlow = 0.0f;
    float beside = 0.0f;
    for (int y = 0; y < kHeight; ++y) {
      for (int x = 0; x < kWidth; ++x) {
        const std::size_t i = Place(x, y);
        const bool edge = x == 0 || y == 0 || x == kWidth - 1 || y == kHeight - 1;
        Colour a = want[i];
        Colour b = got[i];
        worstGlow = std::max(worstGlow, std::abs(b.a - window[i].a));
        a.a = b.a = 0.0f;
        beside = std::max(beside, Difference(got[i], again[i]));
        // At the view's edge the window has other neighbours beside it.
        worst = edge ? worst : std::max(worst, Difference(a, b));
      }
    }
    EXPECT_LT(worst, 0.1f / 255.0f) << "film " << film;
    EXPECT_LT(worstGlow, 1.0e-5f) << "film " << film;
    EXPECT_EQ(beside, 0.0f) << "film " << film;
  }
}

// The anti-aliasing gives the same picture and distances with a group's neighbourhoods read once.
TEST(
  FrameChainShaderTests,
  TheResolveFromTilesIsTheResolve
)
{
  ASSERT_NE(TheGpu().device, nullptr);
  using namespace DirectX;
  const Camera now(0.4f);
  const Camera last(0.4f, 1.5f); // the eye was beside its place
  const std::vector<float> depth = MakeDepth(now);
  const ComPtr<ID3D11ShaderResourceView> depthRead =
    TheGpu().MakeTexture(DXGI_FORMAT_R32_FLOAT, sizeof(float), depth.data());
  const std::vector<Colour> frame = Rounded(MakePicture(1U));
  const ComPtr<ID3D11ShaderResourceView> frameRead =
    TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), frame.data());
  const std::vector<Colour> history = ViewOf(MakePicture(2U));
  const std::vector<std::uint32_t> words = Packed(history);
  std::vector<float> distances(history.size());
  for (std::size_t i = 0; i < distances.size(); ++i) {
    distances[i] = 20.0f + 100.0f * Noise(static_cast<std::uint32_t>(i / 40U));
  }
  const Buffer wide = TheGpu().MakeBuffer(16U, history.size(), history.data());
  const Buffer packed = TheGpu().MakeBuffer(8U, history.size(), words.data());
  const Buffer distanceBuffer = TheGpu().MakeBuffer(4U, distances.size(), distances.data());

  XMFLOAT4X4 rows{};
  XMStoreFloat4x4(&rows, now.viewProjection);
  for (const float valid : {0.0f, 1.0f}) {
    Bindings bindings;
    std::vector<float>& c = bindings.constants;
    Append(c, now.inverse);
    Append(c, last.viewProjection);
    Append(c, {kLeft, kTop, kWidth, kHeight});
    Append(c, {0.9f, valid, 0.0f, 0.0f});
    Append(c, {kLeft, kTop, kWidth, kHeight});
    Append(c, {0.2f, -0.3f, 1.0f, 0.0f});
    Append(c, {rows.m[0][3], rows.m[1][3], rows.m[2][3], rows.m[3][3]});
    Append(c, {kEye[0], kEye[1], kEye[2], 0.0f});
    bindings.reads[1] = distanceBuffer.read.Get();
    bindings.reads[4] = frameRead.Get();
    bindings.reads[6] = depthRead.Get();
    for (const bool words16 : {false, true}) {
      bindings.reads[0] = (words16 ? packed : wide).read.Get();
      const std::string source = std::string(words16 ? "#define TAA_PACKED 1\n" : "") + moho::kTemporalAAShaderSource;
      const auto resolve = [&](const std::string& text, std::vector<float>& distance) {
        const Buffer out = TheGpu().MakeBuffer(words16 ? 8U : 16U, history.size());
        const Buffer outDistance = TheGpu().MakeBuffer(4U, history.size());
        Bindings bound = bindings;
        bound.writes[0] = out.write.Get();
        bound.writes[1] = outDistance.write.Get();
        TheGpu().Dispatch(text, "TaaCS", bound, kWidth, kHeight);
        distance = TheGpu().Read<float>(outDistance);
        std::vector<float> values;
        if (words16) {
          for (const std::uint16_t v : TheGpu().Read<std::uint16_t>(out)) {
            values.push_back(static_cast<float>(v) / 65535.0f);
          }
        } else {
          values = TheGpu().Read<float>(out);
        }
        return values;
      };
      std::vector<float> wantDistance;
      std::vector<float> gotDistance;
      const std::vector<float> want = resolve(source, wantDistance);
      const std::vector<float> got = resolve("#define TAA_TILES 1\n" + source, gotDistance);
      ASSERT_EQ(want.size(), history.size() * 4U);
      ASSERT_EQ(got.size(), want.size());
      int apart = 0;
      int changed = 0;
      for (std::size_t i = 0; i < want.size(); ++i) {
        apart += std::abs(want[i] - got[i]) <= 0.02f / 255.0f ? 0 : 1; // also one that is no number
      }
      for (std::size_t i = 0; i < history.size(); ++i) {
        const Colour& drawn = frame[Place(static_cast<int>(i) % kWidth, static_cast<int>(i) / kWidth)];
        changed += std::abs(want[i * 4U] - drawn.r) > 1.0f / 255.0f ? 1 : 0;
      }
      EXPECT_EQ(apart, 0) << "packed " << words16 << " history " << valid;
      EXPECT_EQ(wantDistance, gotDistance);
      if (valid > 0.0f) {
        EXPECT_GT(changed, kWidth * kHeight / 10); // the history was blended in
      } else {
        EXPECT_EQ(changed, 0);
      }
    }
  }
}

namespace
{
  // ren_WeatherSurfaceTiles: a map of 256 x 256 units with hills, a lake and things standing on it.
  constexpr int kMap = 256;
  constexpr float kWaterLevel = 3.0f;

  /** One view of the map and the weather over it. */
  struct WeatherCase
  {
    const char* name;
    float eye[3];
    float pitch;
    float snow;
    float wet = 0.0f;
    float dim = 0.0f;
    float flash = 0.0f;
    float groundDrawn = 1.0f; // the ground's own snow pass drew
    float propsCarry = 1.0f;  // trees and rocks draw their own snow
    float onUnits = 0.2f;
    float curve = 0.0f;
  };

  [[nodiscard]] std::vector<std::uint16_t> WeatherHeights()
  {
    std::vector<std::uint16_t> raw(static_cast<std::size_t>(kMap * kMap));
    for (int z = 0; z < kMap; ++z) {
      for (int x = 0; x < kMap; ++x) {
        const float height =
          6.0f + 4.0f * std::sin(static_cast<float>(x) * 0.05f) * std::cos(static_cast<float>(z) * 0.07f);
        raw[static_cast<std::size_t>(z * kMap + x)] = static_cast<std::uint16_t>(height * 128.0f);
      }
    }
    return raw;
  }

  [[nodiscard]] float WeatherGround(
    const std::vector<std::uint16_t>& raw,
    const float x,
    const float z
  )
  {
    const auto at = [&raw](const int cellX, const int cellZ) {
      const int cx = std::clamp(cellX, 0, kMap - 1);
      const int cz = std::clamp(cellZ, 0, kMap - 1);
      return static_cast<float>(raw[static_cast<std::size_t>(cz * kMap + cx)]) / 128.0f;
    };
    const float baseX = std::floor(x);
    const float baseZ = std::floor(z);
    const int cx = static_cast<int>(baseX);
    const int cz = static_cast<int>(baseZ);
    const float over = std::lerp(at(cx, cz), at(cx + 1, cz), x - baseX);
    const float under = std::lerp(at(cx, cz + 1), at(cx + 1, cz + 1), x - baseX);
    // the drawn ground strays from the heightfield, on half of the map here and there by enough to count as part unit
    const float strays = x < 110.0f ? 0.1f : 0.16f + 0.18f * std::sin(x * 0.7f) * std::sin(z * 0.9f);
    return std::lerp(over, under, z - baseZ) + strays;
  }

  /** How far along the ray from `eye` the first dome or box stands, or `along` when none is nearer. */
  [[nodiscard]] float WeatherThings(
    const std::vector<std::uint16_t>& raw,
    const float (&eye)[3],
    const DirectX::XMFLOAT3& ray,
    const float along
  )
  {
    float nearest = along;
    for (int z = 0; z < 16; ++z) {
      for (int x = 0; x < 16; ++x) {
        if ((x + z) % 3 != 0) {
          continue;
        }
        const auto seed = static_cast<std::uint32_t>(z * 16 + x);
        const float size = 1.5f + 3.0f * Noise(seed);
        const float centre[3] = {
          static_cast<float>(x) * 16.0f + 4.0f + 8.0f * Noise(seed + 1000U),
          0.0f,
          static_cast<float>(z) * 16.0f + 4.0f + 8.0f * Noise(seed + 2000U),
        };
        const float foot = WeatherGround(raw, centre[0], centre[2]);
        const float from[3] = {eye[0] - centre[0], eye[1] - foot, eye[2] - centre[2]};
        const float way[3] = {ray.x, ray.y, ray.z};
        if (seed % 2U == 0U) {
          const float b = from[0] * way[0] + from[1] * way[1] + from[2] * way[2];
          const float c = from[0] * from[0] + from[1] * from[1] + from[2] * from[2] - size * size;
          const float under = b * b - c;
          if (under > 0.0f && -b - std::sqrt(under) > 0.5f) {
            nearest = std::min(nearest, -b - std::sqrt(under));
          }
        } else {
          float enter = 0.5f;
          float leave = nearest;
          for (int axis = 0; axis < 3; ++axis) {
            const float inverse = 1.0f / (std::fabs(way[axis]) > 1.0e-6f ? way[axis] : 1.0e-6f);
            const float a = (-size - from[axis]) * inverse;
            const float b = (size - from[axis]) * inverse;
            enter = std::max(enter, std::min(a, b));
            leave = std::min(leave, std::max(a, b));
          }
          if (enter < leave) {
            nearest = enter;
          }
        }
      }
    }
    return nearest;
  }

  /** The largest difference of a colour between two pictures, in display levels, and how many pixels differ by more. */
  struct WeatherOff
  {
    float largest = 0.0f;
    int pixels = 0; // by over half a level
  };

  [[nodiscard]] WeatherOff CompareWeather(
    const std::vector<Colour>& a,
    const std::vector<Colour>& b
  )
  {
    WeatherOff found{};
    for (std::size_t i = 0U; i < a.size(); ++i) {
      const float off = 255.0f *
        std::max(
                          {std::fabs(a[i].r - b[i].r),
                           std::fabs(a[i].g - b[i].g),
                           std::fabs(a[i].b - b[i].b),
                           std::fabs(a[i].a - b[i].a)}
        );
      found.largest = std::max(found.largest, off);
      found.pixels += off > 0.5f ? 1 : 0;
    }
    return found;
  }
} // namespace

// Any direction that looks up or level comes back from its 31 bits within a hundredth of a degree.
TEST(
  WeatherSurfaceTiles,
  SlopesKeepTheirDirection
)
{
  Gpu& gpu = TheGpu();
  ASSERT_NE(gpu.device, nullptr);
  constexpr int kSlopes = 1 << 16;
  const std::string source = std::string(moho::kWeatherShaderSource) + R"hlsl(
[numthreads(8, 1, 1)]
void SlopeErrorCS(uint3 id : SV_DispatchThreadID)
{
    float3 n = Hash3(id.x) * 2.0 - 1.0;
    n.y = (id.x % 16u) == 0u ? 0.0 : abs(n.y);
    n = normalize(id.x < 8u ? float3(0.0, 1.0, 0.0) : n);
    const uint packed = PackSlope(n);
    SurfaceOut[id.x] = packed == 0u ? asuint(9.0) : asuint(length(UnpackSlope(packed) - n));
}
)hlsl";
  const Buffer errors = gpu.MakeBuffer(4U, kSlopes);
  Bindings bindings;
  bindings.constants.resize(144U, 0.0f);
  bindings.writes[0] = errors.write.Get();
  gpu.Dispatch(source, "SlopeErrorCS", bindings, kSlopes, 1);
  float largest = 0.0f;
  for (const float error : gpu.Read<float>(errors)) {
    ASSERT_FALSE(std::isnan(error));
    largest = std::max(largest, error);
  }
  std::printf("largest slope error %g\n", largest);
  EXPECT_LT(largest, 1.5e-4f);
}

// An upright wall looks up as much as down, and the last bit of its slope decides which: the passes that need a slope
// must round alike, which a driver only promises for arithmetic marked precise. The software device rounds every pass
// alike and would not show the difference.
TEST(
  WeatherSurfaceTiles,
  SlopesRoundAlikeInEveryPass
)
{
  const std::string source = std::string(moho::kWeatherShaderSource) + R"hlsl(
[numthreads(1, 1, 1)]
void SlopeOnlyCS(uint3 id : SV_DispatchThreadID)
{
    const int2 pixel = int2(id.xy);
    const float depth = SceneDepth.Load(int3(pixel, 0));
    const float3 p = ScenePosition(pixel, depth);
    SurfaceOut[id.x] = asuint(DepthNormal(pixel, depth, p, int2(0, 0), int2(4095, 4095)).y);
    SurfaceOut[id.y] = asuint(FieldHeightAt(p.xz));
}
)hlsl";
  const ComPtr<ID3DBlob> code = Gpu::Compile(source, "SlopeOnlyCS", "cs_5_0");
  ASSERT_NE(code, nullptr);
  ComPtr<ID3DBlob> listing;
  ASSERT_TRUE(SUCCEEDED(D3DDisassemble(code->GetBufferPointer(), code->GetBufferSize(), 0U, nullptr, &listing)));
  std::istringstream lines(static_cast<const char*>(listing->GetBufferPointer()));
  int exact = 0;
  for (std::string line; std::getline(lines, line);) {
    std::istringstream words(line);
    std::string name;
    words >> name;
    if (name == "add" || name == "mul" || name == "mad" || name == "div" || name == "rcp" || name.starts_with("dp")) {
      EXPECT_NE(line.find("[precise"), std::string::npos) << line;
      ++exact;
    }
  }
  EXPECT_GT(exact, 20);
}

// The surface worked out from the marks, in the marked tiles alone and drawn at once, leaves the frame as the whole
// view worked out pixel by pixel and drawn whole does.
TEST(
  WeatherSurfaceTiles,
  SamePicture
)
{
  using namespace DirectX;
  Gpu& gpu = TheGpu();
  ASSERT_NE(gpu.device, nullptr);
  const std::string source(moho::kWeatherShaderSource);
  const std::vector<std::uint16_t> raw = WeatherHeights();
  std::vector<std::uint32_t> packed(raw.size() / 2U);
  for (std::size_t i = 0U; i < raw.size(); ++i) {
    packed[i / 2U] |= static_cast<std::uint32_t>(raw[i]) << (i % 2U * 16U);
  }
  const Buffer heights = gpu.MakeBuffer(4U, packed.size(), packed.data());
  const Buffer info = gpu.MakeBuffer(8U, static_cast<std::size_t>(kMap / 2 * (kMap / 2)));

  constexpr std::size_t kTexels = static_cast<std::size_t>(kTargetWidth * kTargetHeight);
  std::vector<Colour> frame(kTexels);
  std::vector<Colour> casters(kTexels);
  for (std::size_t i = 0U; i < kTexels; ++i) {
    const auto seed = static_cast<std::uint32_t>(i * 7U);
    frame[i] = {Noise(seed), Noise(seed + 1U), Noise(seed + 2U), Noise(seed + 3U)};
    const auto block = static_cast<std::uint32_t>((i / kTargetWidth / 9U) * 64U + i % kTargetWidth / 9U);
    casters[i] = {block % 3U == 0U ? 0.1f : 0.9f, block % 5U == 0U ? 1.0f : 0.0f, 0.0f, 1.0f};
  }
  const auto frameTexture = gpu.MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), frame.data());
  const auto shadowTexture = gpu.MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, sizeof(Colour), casters.data());

  const WeatherCase cases[] = {
    {"full snow", {120.0f, 45.0f, 60.0f}, 0.8f, 1.0f},
    {"near the ground", {120.0f, 17.0f, 100.0f}, 0.5f, 1.0f},
    {"film curve, units as the ground", {60.0f, 30.0f, 90.0f}, 0.7f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1045.7f},
    {"thaw", {120.0f, 30.0f, 60.0f}, 0.8f, 0.45f},
    {"no ground pass", {200.0f, 40.0f, 170.0f}, 0.6f, 0.8f, 0.0f, 0.0f, 0.0f, 0.0f},
    {"trees told from the ground", {120.0f, 30.0f, 60.0f}, 0.8f, 0.9f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f},
    {"no snow on units", {120.0f, 30.0f, 60.0f}, 0.8f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f},
    {"rain on lying snow", {120.0f, 30.0f, 60.0f}, 0.8f, 0.6f, 0.7f, 0.12f, 0.3f},
    {"wet, no rain falling", {120.0f, 30.0f, 60.0f}, 0.8f, 0.6f, 0.7f},
    {"from far above", {128.0f, 420.0f, 40.0f}, 1.2f, 1.0f},
    {"past the map's edge", {250.0f, 25.0f, 200.0f}, 0.4f, 1.0f},
    {"low", {120.0f, 17.0f, 100.0f}, 0.2f, 1.0f},
    {"low, units as the ground", {60.0f, 20.0f, 40.0f}, 0.2f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f},
    {"low, thaw", {30.0f, 14.0f, 60.0f}, 0.2f, 0.6f},
    {"low, across the map to its edge", {20.0f, 40.0f, 10.0f}, 0.2f, 1.0f},
    {"low, past the map's edge", {230.0f, 22.0f, 190.0f}, 0.2f, 1.0f},
    {"low, trees told from the ground", {120.0f, 17.0f, 60.0f}, 0.2f, 0.9f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f},
    {"no ground pass, trees without", {120.0f, 30.0f, 60.0f}, 0.8f, 0.8f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f},
    {"rain on snow, trees without", {120.0f, 30.0f, 60.0f}, 0.8f, 0.6f, 0.7f, 0.12f, 0.3f, 1.0f, 0.0f, 0.5f},
  };
  for (const WeatherCase& now : cases) {
    SCOPED_TRACE(now.name);
    const XMVECTOR towards =
      XMVectorSet(0.4f * std::cos(now.pitch), -std::sin(now.pitch), 0.9f * std::cos(now.pitch), 0.0f);
    const XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
    const XMMATRIX forward = XMMatrixMultiply(
      XMMatrixLookToLH(XMVectorZero(), towards, up),
      XMMatrixPerspectiveFovLH(1.0f, static_cast<float>(kWidth) / static_cast<float>(kHeight), 1.0f, 3000.0f)
    );
    const XMMATRIX inverse = XMMatrixInverse(nullptr, forward);

    std::vector<float> depth(kTexels, 1.0f);
    for (int y = 0; y < kHeight; ++y) {
      for (int x = 0; x < kWidth; ++x) {
        const float ndcX = (static_cast<float>(x) + 0.5f) / kWidth * 2.0f - 1.0f;
        const float ndcY = 1.0f - (static_cast<float>(y) + 0.5f) / kHeight * 2.0f;
        XMFLOAT3 ray{};
        XMStoreFloat3(&ray, XMVector3Normalize(XMVector3TransformCoord(XMVectorSet(ndcX, ndcY, 0.5f, 1.0f), inverse)));
        float along = 1.0f;
        const auto below = [&](const float at) {
          return now.eye[1] + ray.y * at < WeatherGround(raw, now.eye[0] + ray.x * at, now.eye[2] + ray.z * at);
        };
        while (along < 900.0f && !below(along)) {
          along += 0.5f;
        }
        float before = along - 0.5f;
        for (int halve = 0; halve < 12 && along < 900.0f; ++halve) {
          const float middle = (before + along) * 0.5f;
          (below(middle) ? along : before) = middle;
        }
        along = WeatherThings(raw, now.eye, ray, along);
        if (along >= 900.0f) {
          continue;
        }
        XMFLOAT3 clip{};
        XMStoreFloat3(
          &clip, XMVector3TransformCoord(XMVectorSet(ray.x * along, ray.y * along, ray.z * along, 1.0f), forward)
        );
        depth[Place(x, y)] = clip.z;
      }
    }
    const auto depthTexture = gpu.MakeTexture(DXGI_FORMAT_R32_FLOAT, sizeof(float), depth.data());

    Bindings bindings;
    std::vector<float>& constants = bindings.constants;
    Append(constants, forward);
    Append(constants, inverse);
    Append(constants, {kLeft, kTop, kWidth, kHeight});
    Append(constants, {now.eye[0], now.eye[1], now.eye[2], 1.0f});
    Append(constants, {kWaterLevel, now.groundDrawn, now.curve, now.propsCarry});
    Append(constants, {0.0f, 0.0f, 0.0f, now.dim > 0.0f ? 12.3f : 0.0f});
    Append(constants, {0.0f, 0.0f, 0.0f, 0.0f});
    Append(constants, {0.48f, 0.64f, 0.6f, now.flash});
    Append(constants, {0.9f, 0.85f, 0.7f, now.wet});
    Append(constants, {0.5f, 0.55f, 0.6f, now.snow});
    Append(constants, {0.56f, 0.67f, 0.89f, now.dim});
    Append(constants, {kMap, kMap, 0.0f, 0.0f});
    // the sun's shadow map over the whole map, seen from above
    Append(constants, {1.0f / 128.0f, 0.0f, 0.0f, 0.0f});
    Append(constants, {0.0f, 0.0f, -0.01f, 0.0f});
    Append(constants, {0.0f, 1.0f / 128.0f, 0.0f, 0.0f});
    Append(constants, {-1.0f, -1.0f, 0.5f, 1.0f});
    Append(constants, {1.0f, 0.1f, 0.12f, 0.15f});
    constants.resize(constants.size() + 36U, 0.0f); // no cascades
    Append(constants, {1.3f, 1.2f, 1.0f, 1.2f});
    Append(constants, {0.2f, 0.25f, 0.3f, now.dim > 0.0f ? 0.7f : 0.0f});
    Append(constants, {1.0f, 0.97f, 0.92f, now.onUnits});
    Append(constants, {0.24f, 0.2f, 1.0f, 1.0f});
    constants.resize(constants.size() + 8U, 0.0f); // no lightning struck
    ASSERT_EQ(constants.size(), 152U);

    Bindings field = bindings;
    field.reads[1] = heights.read.Get();
    field.writes[1] = info.write.Get();
    gpu.Dispatch(source, "FieldInfoCS", field, kMap / 2, kMap / 2);

    bindings.reads[1] = heights.read.Get();
    bindings.reads[2] = info.read.Get();
    bindings.reads[4] = shadowTexture.Get();
    bindings.reads[5] = frameTexture.Get();
    bindings.reads[6] = depthTexture.Get();
    constexpr std::size_t kSurface = static_cast<std::size_t>(kWidth * kHeight * 2);
    const Buffer whole = gpu.MakeBuffer(4U, kSurface);
    bindings.writes[0] = whole.write.Get();
    gpu.Dispatch(source, "SurfaceCS", bindings, kWidth, kHeight);
    Bindings draw = bindings;
    draw.writes[0] = nullptr;
    draw.reads[0] = whole.read.Get();
    const std::vector<Colour> expected =
      gpu.Draw(source, "SurfaceCompositeVS", "SurfaceCompositePS", draw, frame, Blend::Over);

    constexpr int kTilesAcross = (kWidth + 15) / 16;
    constexpr int kTilesDown = (kHeight + 15) / 16;
    constexpr int kTiles = kTilesAcross * kTilesDown;
    const Buffer marks = gpu.MakeBuffer(4U, static_cast<std::size_t>(kTiles + kWidth * kHeight));
    const Buffer part = gpu.MakeBuffer(4U, kSurface);
    bindings.writes[0] = marks.write.Get();
    gpu.Dispatch(source, "SurfaceMarksCS", bindings, kTilesAcross * 8, kTilesDown * 8);
    bindings.writes[0] = part.write.Get();
    bindings.reads[3] = marks.read.Get();
    gpu.Dispatch(source, "SurfaceMarkedCS", bindings, kWidth, kHeight);
    draw.reads[0] = part.read.Get();
    draw.reads[3] = marks.read.Get();
    draw.vertices = 6U * kTiles;
    const std::vector<Colour> drawn =
      gpu.Draw(source, "SurfaceTilesVS", "SurfaceCompositePS", draw, frame, Blend::Over);
    ASSERT_EQ(expected.size(), kTexels);
    ASSERT_EQ(drawn.size(), kTexels);

    const std::vector<std::uint32_t> marked = gpu.Read<std::uint32_t>(marks);
    const auto tiles = static_cast<int>(std::count(marked.begin(), marked.begin() + kTiles, 1U));
    // A tile without a mark has nothing to draw in the whole view's surface; in the others a slope kept in 31 bits can
    // tip a stored number to its next step, and no further.
    const std::vector<std::uint32_t> all = gpu.Read<std::uint32_t>(whole);
    const std::vector<std::uint32_t> some = gpu.Read<std::uint32_t>(part);
    std::vector<int> shows(static_cast<std::size_t>(kTiles), 0);
    int missed = 0;
    int steps = 0;
    int tipped = 0;
    for (int y = 0; y < kHeight; ++y) {
      for (int x = 0; x < kWidth; ++x) {
        const auto at = static_cast<std::size_t>((y * kWidth + x) * 2);
        const auto tile = static_cast<std::size_t>(y / 16 * kTilesAcross + x / 16);
        const bool drew = (all[at] >> 24U) != 0U || (all[at + 1U] & 0xFFFFFFU) != 0U;
        shows[tile] |= drew ? 1 : 0;
        if (marked[tile] == 0U) {
          missed += drew ? 1 : 0;
          continue;
        }
        int furthest = 0;
        for (std::size_t word = 0U; word < 2U; ++word) {
          for (std::uint32_t shift = 0U; shift < 32U; shift += 8U) {
            const int before = static_cast<int>((all[at + word] >> shift) & 0xFFU);
            const int after = static_cast<int>((some[at + word] >> shift) & 0xFFU);
            furthest = std::max(furthest, std::abs(before - after));
          }
        }
        steps = std::max(steps, furthest);
        tipped += furthest > 0 ? 1 : 0;
      }
    }
    const int idle = tiles - std::accumulate(shows.begin(), shows.end(), 0);
    const WeatherOff changed = CompareWeather(frame, expected);
    const WeatherOff off = CompareWeather(expected, drawn);
    std::printf(
      "%-32s tiles %3d of %d, %3d for nothing, pixels with weather %5d, %3d a step off, largest difference %.3f of "
      "255, %d over half\n",
      now.name,
      tiles,
      kTiles,
      idle,
      changed.pixels,
      tipped,
      off.largest,
      off.pixels
    );
    EXPECT_EQ(missed, 0);
    EXPECT_LE(steps, 1);
    EXPECT_LT(tipped, kWidth * kHeight / 100);
    if (now.onUnits > 0.0f) {
      EXPECT_GT(changed.pixels, 300);
    }
    // bare ground gets no mark, also where a tree has to be told from it first
    if (now.propsCarry < 1.0f) {
      EXPECT_LT(idle, 3);
    }
    // a step of the layers is one display level, one of the added light two
    EXPECT_LT(off.largest, 3.1f);
  }
}

// --- the snow on the ground ---------------------------------------------------------------------------------------
namespace
{
  /** What the ground's snow reads of terrain.fx, made up: a mesh of a grid's triangles over hills, a normal map with
   * ripples, a shadow with soft edges. The view is `View.x` wide and `View.y` high at one unit from the eye. */
  constexpr char kSnowGround[] = R"hlsl(
#pragma pack_matrix(row_major)
float4x4 ViewProjection;
float4 Grid;       // the corner, the size of a cell, cells across
float4 EyeWater;   // the eye, the water's height
float4 SunUp;      // the direction to the sun, 1 for a normal map
float4 SunLight;   // its colour, the multiplier
float4 SkyLight;   // the ambience
float4 ShadowLight; // the shadow's fill
#define CameraPosition EyeWater.xyz
#define WaterElevation EyeWater.w
#define SunDirection SunUp.xyz
#define SunColor SunLight.rgb
#define LightingMultiplier SunLight.w
#define SunAmbience SkyLight.rgb
#define ShadowFillColor ShadowLight.rgb
#define ShadowsEnabled 1
#define NormalSampler 0
struct VS_OUTPUT
{
    float4 mPos : SV_Position;
    float4 mTexWT : TEXCOORD0;
    float4 mTexSS : TEXCOORD1;
    float4 mShadow : TEXCOORD2;
};
float4 SampleScreen(int unused, float4 at)
{
    const float3 n = normalize(float3(0.2 * sin(at.x * 2.1) + 0.05 * sin(at.y * 9.0), 1.0, 0.2 * cos(at.y * 1.7)));
    return float4(SunUp.w > 0.5 ? n * 0.5 + 0.5 : 0.5, 1.0);
}
float ComputeShadow(float4 at)
{
    return saturate(sin(at.x * 0.4) * cos(at.y * 0.3) * 4.0 + 2.5);
}
VS_OUTPUT GroundVS(uint id : SV_VertexID)
{
    const uint across = (uint)Grid.w;
    const uint cell = id / 6u;
    const uint corner = id % 6u;
    const uint2 step = uint2(corner == 2u || corner == 4u || corner == 5u, corner == 1u || corner == 2u || corner == 4u);
    const uint2 node = uint2(cell % across, cell / across) + step;
    float2 at = Grid.xy + Grid.z * float2(node);
    // every 16 rows an upright wall: two rows at one place, the second higher
    at.y -= node.y % 16u == 8u ? Grid.z : 0.0;
    const float height = 2.0 * float((node.y + 8u) / 16u) + 6.0 +
        4.0 * sin(at.x * 0.05) * cos(at.y * 0.07) + 0.3 * sin(at.x * 0.9) * sin(at.y * 0.7);
    VS_OUTPUT vertex;
    vertex.mPos = mul(float4(at.x, height, at.y, 1.0), ViewProjection);
    vertex.mTexWT = float4(at, height, 1.0);
    vertex.mTexSS = float4(at, 0.0, 1.0);
    vertex.mShadow = float4(at, 0.0, 1.0);
    return vertex;
}
)hlsl";

  struct SnowCase
  {
    const char* name;
    float away;  // from the eye to the ground looked at
    float pitch; // down
    float pixel; // its width at one unit from the eye
    float snow;
    bool map = true;
    float water = 0.0f;
    float curve = 0.0f;
    float limit = 0.6f; // levels of 255
  };

  /** What the HDR pass's curve (`packed` as WeatherSnowParams.w) shows of a picture; the picture itself without one. */
  [[nodiscard]] std::vector<Colour> Developed(
    std::vector<Colour> picture,
    const float packed
  )
  {
    if (packed > 0.5f) {
      const auto shown = [film = packed < 2000.0f, knee = packed - std::floor(packed)](const float c) {
        const float light = std::pow(std::max(c, 0.0f), 2.2f);
        const float y = 1.1f * light;
        const float span = 1.0f - knee;
        const float out = film ? y * (2.51f * y + 0.03f) / (y * (2.43f * y + 0.59f) + 0.14f)
                               : std::min(light, knee) + span * (1.0f - std::exp(-std::max(light - knee, 0.0f) / span));
        return std::pow(std::clamp(out, 0.0f, 1.0f), 1.0f / 2.2f);
      };
      for (Colour& pixel : picture) {
        pixel.r = shown(pixel.r);
        pixel.g = shown(pixel.g);
        pixel.b = shown(pixel.b);
      }
    }
    return picture;
  }

  /** The snow's text without the techniques, which only the effect layers read. */
  [[nodiscard]] std::string WithoutTechnique(
    const std::string_view source
  )
  {
    return std::string(source.substr(0U, source.find("\ntechnique ")));
  }
} // namespace

// The snow drawn from noises a block of pixels shares is the snow that works out every noise at every pixel, close to
// the ground and far from it, thawing, along water, without a normal map, on a 4K screen's pixels and larger ones.
TEST(
  WeatherSnowQuads,
  SamePicture
)
{
  using namespace DirectX;
  Gpu& gpu = TheGpu();
  ASSERT_NE(gpu.device, nullptr);
  const std::string source = kSnowGround + WithoutTechnique(moho::kWeatherSnowSource) + moho::kQuadShareShaderHelpers +
    WithoutTechnique(moho::kWeatherSnowLeanSource) +
    "\nfloat4 WholePS(VS_OUTPUT input) : SV_Target { return WeatherSnowPS(input); }"
    "\nfloat4 QuadsPS(VS_OUTPUT input) : SV_Target { return WeatherSnowLeanPS(input); }";
  constexpr float kFine = 0.00033f; // 3840 pixels across the game's view
  const SnowCase cases[] = {
    {"at the ground", 8.0f, 0.8f, kFine, 1.0f},
    {"close", 23.5f, 0.9f, kFine, 1.0f, true, 0.0f, 0.0f, 2.5f},
    {"close, thawing", 23.5f, 0.9f, kFine, 0.45f},
    {"close, 1080 rows", 23.5f, 0.9f, 2.0f * kFine, 0.8f, true, 0.0f, 0.0f, 2.5f},
    {"mid", 70.0f, 1.0f, kFine, 1.0f},
    {"mid, thawing", 70.0f, 1.0f, kFine, 0.5f},
    {"mid, falling", 70.0f, 1.0f, kFine, 0.35f},
    {"mid, no normal map", 70.0f, 1.0f, kFine, 0.8f, false},
    {"mid, water", 70.0f, 1.0f, kFine, 0.9f, true, 16.4f},
    {"mid, film curve", 70.0f, 1.0f, kFine, 1.0f, true, 0.0f, 1100.0f},
    {"mid, roll-off", 70.0f, 1.0f, kFine, 1.0f, true, 0.0f, 2100.7f},
    {"mid, 1440 rows", 70.0f, 1.0f, 1.5f * kFine, 0.7f},
    {"mid, 1080 rows", 70.0f, 1.0f, 2.0f * kFine, 0.7f},
    {"half far", 130.0f, 1.1f, kFine, 0.7f},
    {"far", 235.0f, 1.2f, kFine, 0.7f},
    {"far, 1080 rows", 235.0f, 1.2f, 2.0f * kFine, 0.5f},
    {"strategic", 550.0f, 1.45f, kFine, 0.6f},
    {"strategic, 1080 rows", 550.0f, 1.45f, 2.0f * kFine, 0.6f},
    {"low, close", 23.5f, 0.2f, kFine, 1.0f, true, 0.0f, 0.0f, 2.5f},
    {"low", 70.0f, 0.2f, kFine, 1.0f},
    {"low, thawing", 70.0f, 0.2f, kFine, 0.6f},
    {"low, no normal map", 70.0f, 0.2f, kFine, 1.0f, false},
    {"low, 1080 rows", 70.0f, 0.2f, 2.0f * kFine, 0.8f},
    {"low, far", 235.0f, 0.2f, kFine, 0.8f},
  };
  constexpr std::uint32_t kCells = 160U;
  constexpr float kAt[3] = {417.3f, 6.0f + 2.0f * static_cast<float>(kCells / 32U), 288.9f};
  for (const SnowCase& now : cases) {
    SCOPED_TRACE(now.name);
    const XMVECTOR towards =
      XMVectorSet(0.4f * std::cos(now.pitch), -std::sin(now.pitch), 0.9165f * std::cos(now.pitch), 0.0f);
    const XMVECTOR eye = XMVectorSubtract(XMVectorSet(kAt[0], kAt[1], kAt[2], 1.0f), XMVectorScale(towards, now.away));
    const XMMATRIX view = XMMatrixLookToLH(eye, towards, XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
    const XMMATRIX projection = XMMatrixPerspectiveLH(
      now.pixel * static_cast<float>(kWidth), now.pixel * static_cast<float>(kHeight), 1.0f, 3000.0f
    );
    const float wide = 2.0f * now.away * now.pixel * static_cast<float>(kWidth) / std::sin(now.pitch) + 20.0f;
    const float cell = std::max(1.0f, wide / static_cast<float>(kCells));
    const float corner = 0.5f * cell * static_cast<float>(kCells);
    XMFLOAT3 at{};
    XMStoreFloat3(&at, eye);
    Bindings bindings;
    Append(bindings.constants, XMMatrixMultiply(view, projection));
    Append(bindings.constants, {kAt[0] - corner, kAt[2] - corner, cell, static_cast<float>(kCells)});
    Append(bindings.constants, {at.x, at.y, at.z, now.water});
    Append(bindings.constants, {0.48f, 0.64f, 0.6f, now.map ? 1.0f : 0.0f});
    Append(bindings.constants, {1.35f, 1.2f, 1.0f, 1.3f});
    Append(bindings.constants, {0.1f, 0.12f, 0.16f, 0.0f});
    Append(bindings.constants, {0.2f, 0.22f, 0.3f, 0.0f});
    Append(bindings.constants, {0.0f, now.snow, 0.0f, 0.0f});    // WeatherGround
    Append(bindings.constants, {0.0f, 0.866f, 0.5f, now.curve}); // WeatherSnowParams
    Append(bindings.constants, {1.0f, 0.98f, 0.95f, 0.0f});      // WeatherSnowTint
    bindings.vertices = 6U * kCells * kCells;
    const std::vector<Colour> bare(
      static_cast<std::size_t>(kTargetWidth * kTargetHeight), Colour{0.15f, 0.12f, 0.08f, 0.0f}
    );
    const std::vector<Colour> whole =
      Developed(gpu.Draw(source, "GroundVS", "WholePS", bindings, bare, Blend::Alpha), now.curve);
    const std::vector<Colour> quads =
      Developed(gpu.Draw(source, "GroundVS", "QuadsPS", bindings, bare, Blend::Alpha), now.curve);
    ASSERT_EQ(whole.size(), bare.size());
    ASSERT_EQ(quads.size(), bare.size());
    const WeatherOff snowed = CompareWeather(Developed(bare, now.curve), whole);
    const WeatherOff off = CompareWeather(whole, quads);
    double total = 0.0;
    for (std::size_t i = 0U; i < whole.size(); ++i) {
      total += std::fabs(whole[i].g - quads[i].g);
    }
    std::printf(
      "%-22s pixels with snow %5d of %d, largest difference %.3f of 255, %d over half, mean %.4f\n",
      now.name,
      snowed.pixels,
      kWidth * kHeight,
      off.largest,
      off.pixels,
      255.0 * total / static_cast<double>(kWidth * kHeight)
    );
    EXPECT_GT(snowed.pixels, 300);
    EXPECT_LT(off.largest, now.limit);
    EXPECT_LT(off.pixels, kWidth * kHeight / 500); // the glitter's sharp points alone
  }
}

// --- the grass ------------------------------------------------------------------------------------------------------

namespace
{
  const std::string kGrass = moho::kGrassCoverShaderSource;

  constexpr int kField = 257; // samples of the made-up map across and down, one a world unit
  constexpr float kFieldWater = 21.0f;
  constexpr std::uint32_t kGrassTufts = 1U << 17U;
  constexpr std::uint32_t kGrassBehind = 65536U + 32768U; // room for stones and plants behind the tufts

  /** Hills between about 18 and 34 with steep sides, in 1/128 units as the engine holds them. */
  [[nodiscard]] const std::vector<std::uint16_t>& FieldHeights()
  {
    static const std::vector<std::uint16_t> sHeights = [] {
      std::vector<std::uint16_t> heights;
      for (int z = 0; z < kField; ++z) {
        for (int x = 0; x < kField; ++x) {
          const float wave = 3.0f * std::sin(0.05f * static_cast<float>(x)) * std::cos(0.07f * static_cast<float>(z));
          const float plateau = std::clamp(std::sin(0.031f * static_cast<float>(x + 2 * z)) * 6.0f, -1.0f, 1.0f);
          const float height =
            24.0f + wave + 3.5f * plateau + 0.15f * Noise(static_cast<std::uint32_t>(z * kField + x));
          heights.push_back(static_cast<std::uint16_t>(height * 128.0f));
        }
      }
      return heights;
    }();
    return sHeights;
  }

  [[nodiscard]] float FieldAt(
    const float x,
    const float z
  )
  {
    const int cellX = std::clamp(static_cast<int>(std::floor(x)), 0, kField - 2);
    const int cellZ = std::clamp(static_cast<int>(std::floor(z)), 0, kField - 2);
    const auto at = [&](const int dx, const int dz) {
      return static_cast<float>(FieldHeights()[static_cast<std::size_t>((cellZ + dz) * kField + cellX + dx)]) / 128.0f;
    };
    const float fx = x - static_cast<float>(cellX);
    const float fz = z - static_cast<float>(cellZ);
    return std::lerp(std::lerp(at(0, 0), at(1, 0), fx), std::lerp(at(0, 1), at(1, 1), fx), fz);
  }

  struct GrassScene
  {
    float eye[3];
    float pitch;
    float heading;
  };

  // From high up, close, low over the hills with sky, straight down, among the hills, and where the carpet begins in
  // the middle of the view.
  constexpr GrassScene kGrassScenes[] = {
    {{128.0f, 70.0f, 60.0f}, 1.0f, 0.3f},
    {{128.0f, 70.0f, 128.0f}, 1.0f, 2.4f},
    {{128.0f, 38.0f, 90.0f}, 0.9f, 0.3f},
    {{128.0f, 110.0f, 128.0f}, 1.2f, 4.0f},
    {{60.0f, 45.0f, 60.0f}, 0.2f, 0.8f},
    {{200.0f, 40.0f, 180.0f}, 0.45f, 3.9f},
    {{128.0f, 60.0f, 128.0f}, 1.56f, 0.0f},
    {{128.0f, 30.0f, 128.0f}, 0.1f, 1.7f},
    {{128.0f, 29.0f, 40.0f}, 0.6f, 5.2f},
    {{128.0f, 45.0f, 90.0f}, 1.0f, 0.3f},
    {{70.0f, 44.0f, 170.0f}, 0.75f, 2.0f},
  };

  struct GrassView
  {
    DirectX::XMFLOAT4X4 fromClip{};
    std::vector<float> constants;
    std::vector<float> depth;
    float reach = 0.0f;
    float half = 0.0f;
    float carpetFrom = 0.0f;

    // places in the constants, in floats
    static constexpr std::size_t kGrid = 40;
    static constexpr std::size_t kLook = 56;

    explicit GrassView(
      const GrassScene& scene,
      const bool strata
    )
    {
      using namespace DirectX;
      const XMVECTOR towards = XMVectorSet(
        std::sin(scene.heading) * std::cos(scene.pitch),
        -std::sin(scene.pitch),
        std::cos(scene.heading) * std::cos(scene.pitch),
        0.0f
      );
      const XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
      const XMMATRIX projection =
        XMMatrixPerspectiveFovLH(0.7f, static_cast<float>(kWidth) / static_cast<float>(kHeight), 1.0f, 2000.0f);
      const XMMATRIX turned = XMMatrixMultiply(XMMatrixLookToLH(XMVectorZero(), towards, up), projection);
      const XMMATRIX inverse = XMMatrixInverse(nullptr, turned);
      const XMMATRIX viewProjection = XMMatrixMultiply(
        XMMatrixLookToLH(XMVectorSet(scene.eye[0], scene.eye[1], scene.eye[2], 1.0f), towards, up), projection
      );
      XMStoreFloat4x4(&fromClip, inverse);

      const float pixelsPerUnit = kHeight * 0.5f / std::tan(0.35f);
      const float tallest = 0.6f;
      const float minPixels = 0.6f;
      reach = tallest * pixelsPerUnit / minPixels;
      const float above = std::max(scene.eye[1] - std::max(FieldAt(scene.eye[0], scene.eye[2]), kFieldWater), 0.0f);
      half = std::sqrt(std::max(reach * reach - above * above, 0.0f));
      carpetFrom = 0.2f * reach;
      Append(constants, inverse);
      Append(constants, viewProjection);
      Append(constants, {kLeft, kTop, kWidth, kHeight});
      Append(constants, {scene.eye[0], scene.eye[1], scene.eye[2], pixelsPerUnit});
      Append(constants, {0.0f, 0.0f, 0.0f, 0.0f}); // the cells
      Append(constants, {kField, kField, kFieldWater, kGrassTufts});
      Append(constants, {tallest, 0.85f, reach, 1.0f});
      Append(constants, {0.866f, 0.5f, 0.0f, minPixels});
      Append(constants, {0.0f, 0.0f, 0.0f, 0.0f});
      Append(constants, {0.15f, half, 1.0f, 1.0f});
      Append(constants, {strata ? 1.0f : 0.0f, kField - 1, kField - 1, 0.0f});
      Append(constants, {0.3f, 1.0f, 0.0f, 2.0f, 1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 0.0f, 0.0f, 1.0f});
      Append(constants, {0.4f, 0.8f, 0.4f, 3.0f});
      Append(constants, {0.05f, 0.0f, 0.0f, 0.0f}); // no memory: a frame of its own
      Append(constants, {0.4f, 0.45f, 0.5f, 1.0f});
      Append(constants, {2.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f});
      Append(constants, {1.0f, 1.0f, 1.0f, 0.0f});
      Append(constants, {0.5f, 0.5f, 0.6f, 0.0f});
      EXPECT_EQ(constants.size(), 112U);

      // the ground as the camera sees it, with a few blocks standing in front of it
      depth.assign(static_cast<std::size_t>(kTargetWidth * kTargetHeight), 1.0f);
      for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
          const float ndcX = (static_cast<float>(x) + 0.5f) / kWidth * 2.0f - 1.0f;
          const float ndcY = 1.0f - (static_cast<float>(y) + 0.5f) / kHeight * 2.0f;
          XMFLOAT3 ray{};
          XMStoreFloat3(
            &ray, XMVector3Normalize(XMVector3TransformCoord(XMVectorSet(ndcX, ndcY, 0.5f, 1.0f), inverse))
          );
          float along = 1.0f;
          const auto over = [&](const float t) {
            return scene.eye[1] + ray.y * t - FieldAt(scene.eye[0] + ray.x * t, scene.eye[2] + ray.z * t);
          };
          while (along < 600.0f && over(along) > 0.0f) {
            along += 0.25f;
          }
          if (along >= 600.0f) {
            continue;
          }
          float before = along - 0.25f;
          for (int k = 0; k < 12; ++k) {
            const float middle = 0.5f * (before + along);
            (over(middle) > 0.0f ? before : along) = middle;
          }
          if ((x / 17 + y / 23) % 7 == 0) {
            along *= 0.8f;
          }
          XMFLOAT3 clip{};
          XMStoreFloat3(
            &clip, XMVector3TransformCoord(XMVectorSet(ray.x * along, ray.y * along, ray.z * along, 1.0f), turned)
          );
          depth[Place(x, y)] = clip.z;
        }
      }
    }
  };

  /** Everything the grass's passes read but the frame. */
  struct GrassInputs
  {
    Buffer heights;
    Buffer decals;
    Buffer sun;
    ComPtr<ID3D11ShaderResourceView> depth;
    ComPtr<ID3D11ShaderResourceView> strata;

    explicit GrassInputs(
      const GrassView& view
    )
    {
      std::vector<std::uint32_t> packed((FieldHeights().size() + 1U) / 2U, 0U);
      for (std::size_t i = 0; i < FieldHeights().size(); ++i) {
        packed[i / 2U] |= static_cast<std::uint32_t>(FieldHeights()[i]) << (i % 2U * 16U);
      }
      heights = TheGpu().MakeBuffer(4U, packed.size(), packed.data());
      const int blocks = ((kWidth + 1) / 2) * ((kHeight + 1) / 2);
      std::vector<float> marks;
      std::vector<Colour> sunny;
      for (int i = 0; i < blocks; ++i) {
        marks.push_back(i / 9 % 13 == 0 ? Noise(static_cast<std::uint32_t>(i)) : 0.0f);
        sunny.push_back({0.2f * Noise(static_cast<std::uint32_t>(i / 40)), i / 31 % 5 == 0 ? 0.3f : 1.0f, 0.0f, 0.0f});
      }
      decals = TheGpu().MakeBuffer(4U, marks.size(), marks.data());
      sun = TheGpu().MakeBuffer(16U, sunny.size(), sunny.data());
      depth = TheGpu().MakeTexture(DXGI_FORMAT_R32_FLOAT, 4U, view.depth.data());
      const std::vector<Colour> masks = MakePicture(9U);
      strata = TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, 16U, masks.data());
    }

    void Bind(
      Bindings& bindings,
      ID3D11ShaderResourceView* const frame
    ) const
    {
      bindings.reads[1] = heights.read.Get();
      bindings.reads[2] = decals.read.Get();
      bindings.reads[3] = sun.read.Get();
      bindings.reads[4] = frame;
      bindings.reads[5] = strata.Get();
      bindings.reads[6] = depth.Get();
    }
  };

  /** The lit ground: meadow, dry earth and white patches, some of it brighter than a window can show. */
  [[nodiscard]] std::vector<Colour> GroundPicture()
  {
    std::vector<Colour> picture;
    for (int y = 0; y < kTargetHeight; ++y) {
      for (int x = 0; x < kTargetWidth; ++x) {
        const float grain = 0.05f * Noise(static_cast<std::uint32_t>(y * kTargetWidth + x) + 31U);
        const int patch = (x / 19 + y / 13) % 6;
        picture.push_back(
          patch == 0     ? Colour{0.8f + grain, 0.82f + grain, 0.85f + 9.0f * grain, 0.0f}
            : patch == 1 ? Colour{0.4f + grain, 0.33f, 0.2f, 0.0f}
                         : Colour{0.18f + grain, 0.3f + grain, 0.1f, 0.0f}
        );
      }
    }
    return picture;
  }

  struct GrassTuft
  {
    float values[8];

    [[nodiscard]] bool operator<(
      const GrassTuft& other
    ) const
    {
      return std::lexicographical_compare(values, values + 8, other.values, other.values + 8);
    }
    [[nodiscard]] bool operator==(const GrassTuft&) const = default;
  };

  struct GrassLists
  {
    std::vector<GrassTuft> lists[5]; // tufts, stones small and near, leaves and stalks, each in order of its values
    std::size_t groups = 0;
  };

  /** Runs the engine's rings over the ground as GrassCover::Render does, all of each square or what the view shows. */
  [[nodiscard]] GrassLists ListGrass(
    const GrassScene& scene,
    const GrassView& view,
    const GrassInputs& inputs,
    ID3D11ShaderResourceView* const frame,
    const bool inView
  )
  {
    Gpu& gpu = TheGpu();
    const Buffer tufts = gpu.MakeBuffer(32U, kGrassTufts + kGrassBehind);
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = 9U * 16U;
    desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
    desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS;
    Buffer args;
    gpu.device->CreateBuffer(&desc, nullptr, &args.buffer);
    D3D11_UNORDERED_ACCESS_VIEW_DESC raw{};
    raw.Format = DXGI_FORMAT_R32_TYPELESS;
    raw.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
    raw.Buffer.NumElements = 9U * 4U;
    raw.Buffer.Flags = D3D11_BUFFER_UAV_FLAG_RAW;
    gpu.device->CreateUnorderedAccessView(args.buffer.Get(), &raw, &args.write);

    Bindings bindings;
    bindings.constants = view.constants;
    bindings.writes[0] = tufts.write.Get();
    bindings.writes[1] = args.write.Get();
    gpu.Dispatch(kGrass, "GrassClearCS", bindings, 1, 1);
    inputs.Bind(bindings, frame);

    const auto [lowest, highest] = std::ranges::minmax(FieldHeights());
    const moho::GrassGround ground = moho::GrassGroundInView(
      &view.fromClip.m[0][0], scene.eye, std::max(lowest / 128.0f, kFieldWater), highest / 128.0f, view.reach
    );
    GrassLists result;
    float inner = 0.0f;
    for (int ring = 0; ring < 8 && inner < view.half; ++ring) {
      const float cell = 0.15f * static_cast<float>(1 << ring);
      const float outer = std::min(cell * 256.0f, view.half);
      const std::uint32_t side = static_cast<std::uint32_t>(std::ceil(2.0f * outer / cell)) + 1U;
      const double first[2] = {std::floor((scene.eye[0] - outer) / cell), std::floor((scene.eye[2] - outer) / cell)};
      moho::GrassCells cells{{first[0], first[1]}, {side, side}};
      if (inView) {
        cells = moho::GrassCellsIn(ground, first, side, cell);
      }
      float* const grid = bindings.constants.data() + GrassView::kGrid;
      grid[0] = static_cast<float>(cells.first[0]);
      grid[1] = static_cast<float>(cells.first[1]);
      grid[2] = static_cast<float>(std::max(cells.count[0], cells.count[1]));
      grid[3] = cell;
      float* const look = bindings.constants.data() + GrassView::kLook;
      look[1] = inner;
      look[2] = outer;
      look[3] = static_cast<float>(ring);
      if (cells.count[0] > 0U && cells.count[1] > 0U) {
        gpu.Dispatch(
          kGrass, "GrassCullCS", bindings, static_cast<int>(cells.count[0]), static_cast<int>(cells.count[1])
        );
      }
      result.groups += (cells.count[0] + 7U) / 8U * ((cells.count[1] + 7U) / 8U);
      inner = outer;
    }

    const std::vector<std::uint32_t> counts = gpu.Read<std::uint32_t>(args);
    const std::vector<GrassTuft> all = gpu.Read<GrassTuft>(tufts);
    const std::size_t starts[6] = {
      0U,
      kGrassTufts,
      kGrassTufts + 57344U,
      kGrassTufts + 65536U,
      kGrassTufts + 65536U + 16384U,
      kGrassTufts + kGrassBehind,
    };
    const std::size_t countAt[5] = {1U, 5U, 13U, 21U, 29U};
    for (std::size_t k = 0; k < 5U; ++k) {
      const std::size_t count = counts[countAt[k]];
      EXPECT_LE(starts[k] + count, starts[k + 1U]) << "the list ran over, so what is in it depends on the order";
      const auto start = all.begin() + static_cast<std::ptrdiff_t>(starts[k]);
      result.lists[k].assign(start, start + static_cast<std::ptrdiff_t>(std::min(count, starts[k + 1U] - starts[k])));
      std::sort(result.lists[k].begin(), result.lists[k].end());
    }
    return result;
  }
} // namespace

// The cells left out are ones no tuft, stone or plant of the view stands on: the lists hold the same.
TEST(
  GrassCullView,
  SameTufts
)
{
  const std::vector<Colour> picture = GroundPicture();
  const ComPtr<ID3D11ShaderResourceView> frame =
    TheGpu().MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, 16U, picture.data());
  for (const GrassScene& scene : kGrassScenes) {
    const GrassView view(scene, true);
    const GrassInputs inputs(view);
    const GrassLists whole = ListGrass(scene, view, inputs, frame.Get(), false);
    const GrassLists part = ListGrass(scene, view, inputs, frame.Get(), true);
    std::printf(
      "eye %.0f, pitch %.2f: %zu tufts, %zu stones, %zu plants; %zu of %zu groups\n",
      scene.eye[1],
      scene.pitch,
      whole.lists[0].size(),
      whole.lists[1].size() + whole.lists[2].size(),
      whole.lists[3].size() + whole.lists[4].size(),
      part.groups,
      whole.groups
    );
    if (view.half > 0.0f) {
      EXPECT_GT(whole.lists[0].size(), 100U);
      EXPECT_LT(part.groups, whole.groups);
    }
    for (std::size_t k = 0; k < 5U; ++k) {
      EXPECT_TRUE(whole.lists[k] == part.lists[k])
        << "list " << k << " at eye " << scene.eye[1] << ", pitch " << scene.pitch;
    }
  }
}

// The part left out holds no meadow past the tufts, and what the pass needs of the ground's colour is the same kept
// before the tufts as read from a copy without them.
TEST(
  GrassCarpetFar,
  SamePicture
)
{
  Gpu& gpu = TheGpu();
  const std::vector<Colour> picture = GroundPicture();
  const std::vector<Colour> covered = MakePicture(4U); // the frame with the tufts on it
  const ComPtr<ID3D11ShaderResourceView> frame = gpu.MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, 16U, picture.data());
  const ComPtr<ID3D11ShaderResourceView> later = gpu.MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, 16U, covered.data());
  const std::vector<Colour> lit = Filled({0.5f, 0.5f, 0.5f, 0.0f});
  const int blocks = ((kWidth + 1) / 2) * ((kHeight + 1) / 2);
  int cut = 0;
  for (const bool strata : {true, false}) {
    for (const GrassScene& scene : kGrassScenes) {
      const GrassView view(scene, strata);
      const GrassInputs inputs(view);
      const auto run = [&](const bool cheaper) {
        const float lowest = static_cast<float>(std::ranges::min(FieldHeights())) / 128.0f;
        const moho::GrassCarpetCut part = cheaper
          ? moho::GrassCarpetFarPart(
              &view.fromClip.m[0][0], scene.eye[1], std::max(lowest, kFieldWater), view.carpetFrom, kWidth, kHeight
            )
          : moho::GrassCarpetWhole(kWidth, kHeight);
        if (cheaper) {
          float without = 0.0f;
          for (int band = 0; band * part.rows < kHeight; ++band) {
            without += (part.without[band][1] - part.without[band][0]) *
              static_cast<float>(std::min(part.rows, kHeight - band * part.rows));
          }
          const float share = without / static_cast<float>(kWidth * kHeight);
          cut += share > 0.2f ? 1 : 0;
          std::printf("eye %.0f, pitch %.2f: %.0f %% left out\n", scene.eye[1], scene.pitch, 100.0f * share);
        }
        if (part.last == 0) {
          return lit;
        }
        const int down = moho::GrassCarpetBlockRows(part.last, kHeight);
        const Buffer carpet = gpu.MakeBuffer(4U, static_cast<std::size_t>(blocks) * 2U);
        Bindings bindings;
        bindings.constants = view.constants;
        bindings.constants[GrassView::kLook + 1U] = 0.7f;
        bindings.constants[GrassView::kGrid] = cheaper ? 1.0f : 0.0f;
        bindings.constants[GrassView::kGrid + 1U] = static_cast<float>(part.rows);
        bindings.constants.insert(bindings.constants.end(), &part.without[0][0], &part.without[0][0] + 64);
        bindings.writes[0] = carpet.write.Get();
        inputs.Bind(bindings, frame.Get());
        if (cheaper) {
          gpu.Dispatch(kGrass, "GrassCarpetGroundCS", bindings, (kWidth + 1) / 2, down);
          inputs.Bind(bindings, later.Get());
        }
        gpu.Dispatch(kGrass, "GrassCarpetCS", bindings, (kWidth + 1) / 2, down);
        Bindings draw;
        draw.constants = bindings.constants;
        draw.reads[0] = carpet.read.Get();
        draw.vertices = moho::GrassCarpetCut::kBands * 12U;
        return gpu.Draw(kGrass, "GrassCarpetVS", "GrassCarpetPS", draw, lit, Blend::Multiply);
      };
      const std::vector<Colour> before = run(false);
      const std::vector<Colour> after = run(true);
      ASSERT_EQ(before.size(), after.size());
      float worst = 0.0f;
      std::size_t meadow = 0;
      for (std::size_t i = 0; i < before.size(); ++i) {
        worst = std::max(worst, Difference(before[i], after[i]));
        meadow += Difference(before[i], lit[i]) > 0.0f ? 1U : 0U;
      }
      std::printf("  %zu pixels of meadow, largest difference %.4f of 255\n", meadow, worst * 255.0f);
      EXPECT_LE(worst * 255.0f, 0.5f) << "eye " << scene.eye[1] << ", pitch " << scene.pitch;
    }
  }
  EXPECT_GE(cut, 4);
}

// The marks of the decals are the same from the target itself, whatever light it holds, as from its copy in 8 bits.
TEST(
  GrassDecalCopies,
  SameMarks
)
{
  Gpu& gpu = TheGpu();
  std::vector<Colour> before = GroundPicture();
  std::vector<Colour> after = before;
  for (int y = 0; y < kTargetHeight; ++y) {
    for (int x = 0; x < kTargetWidth; ++x) {
      if ((x / 23 + y / 17) % 3 == 0) {
        Colour& c = after[static_cast<std::size_t>(y * kTargetWidth + x)];
        const float drawn = Noise(static_cast<std::uint32_t>(y * kTargetWidth + x));
        c = {c.r * (1.2f - drawn), c.g + 0.6f * drawn, c.b * (1.0f + drawn), 0.0f};
      }
    }
  }
  before = Rounded(before);
  const std::vector<Colour> copied = Rounded(after);
  const ComPtr<ID3D11ShaderResourceView> first = gpu.MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, 16U, before.data());
  const auto marks = [&](const std::vector<Colour>& second, const float inPlace) {
    const int across = (kWidth + 1) / 2;
    const int down = (kHeight + 1) / 2;
    const Buffer out = gpu.MakeBuffer(4U, static_cast<std::size_t>(across * down));
    const ComPtr<ID3D11ShaderResourceView> read = gpu.MakeTexture(DXGI_FORMAT_R32G32B32A32_FLOAT, 16U, second.data());
    Bindings bindings;
    bindings.constants.resize(112U, 0.0f);
    bindings.constants[32] = kLeft;
    bindings.constants[33] = kTop;
    bindings.constants[34] = kWidth;
    bindings.constants[35] = kHeight;
    bindings.constants[GrassView::kLook] = inPlace;
    bindings.reads[4] = first.Get();
    bindings.reads[5] = read.Get();
    bindings.writes[0] = out.write.Get();
    gpu.Dispatch(kGrass, "GrassDecalMaskCS", bindings, across, down);
    return gpu.Read<float>(out);
  };
  const std::vector<float> old = marks(copied, 0.0f);
  const std::vector<float> now = marks(after, 1.0f);
  float worst = 0.0f;
  std::size_t marked = 0;
  for (std::size_t i = 0; i < old.size(); ++i) {
    worst = std::max(worst, std::isfinite(old[i] + now[i]) ? std::abs(old[i] - now[i]) : 1.0e9f);
    marked += old[i] > 0.0f ? 1U : 0U;
  }
  std::printf("%zu of %zu marked, largest difference %g\n", marked, old.size(), worst);
  EXPECT_GT(marked, old.size() / 10U);
  EXPECT_LT(marked, old.size());
  EXPECT_LE(worst, 1.0e-4f);
}
