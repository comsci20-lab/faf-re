// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Host tests of the cheaper forms of the full-view passes: the engine's HLSL runs on a software Direct3D 11 device
// (WARP) once as it was and once as the switch makes it, over the same made-up frame, and the two pictures are
// compared. ren_SkySimRows, ren_AtmospherePack, ren_AtmosphereQuads, ren_HdrUiCut, ren_HdrUiRect, ren_OutputDirect,
// ren_TaaTiles.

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
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "moho/render/AtmosphereShader.h"
#include "moho/render/HdrShader.h"
#include "moho/render/PostShader.h"
#include "moho/render/QuadShare.h"
#include "moho/render/SkyRows.h"
#include "moho/render/SkySimShader.h"
#include "moho/render/TemporalAAShader.h"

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
      ComPtr<ID3DBlob> code;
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
      const int down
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
      context->Dispatch(static_cast<UINT>(across + 7) / 8U, static_cast<UINT>(down + 7) / 8U, 1U);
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
      state.SrcBlend = blend == Blend::Multiply ? D3D11_BLEND_ZERO : D3D11_BLEND_ONE;
      state.DestBlend = blend == Blend::Multiply ? D3D11_BLEND_SRC_COLOR : D3D11_BLEND_ZERO;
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
      context->PSSetConstantBuffers(0, 1, constants.GetAddressOf());
      context->PSSetShaderResources(0, 8, bindings.reads);
      context->PSSetSamplers(0, 1, sampler.GetAddressOf());
      context->Draw(3, 0);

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

// --- the height fog -----------------------------------------------------------------------------------------------

namespace
{
  /** Height fog and haze over the terrain of MakeDepth, light and shade in patches. */
  struct FogScene
  {
    static constexpr int kAcross = (kWidth + 1) / 2;
    static constexpr int kDown = (kHeight + 1) / 2;
    ComPtr<ID3D11ShaderResourceView> depthRead;
    Buffer field;
    Buffer sun;
    Buffer horizon;
    Bindings bindings;

    FogScene()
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
        ring[i] = {0.5f + 0.5f * Noise(static_cast<std::uint32_t>(i)), 1.4f, 0.9f, 1.0f};
      }
      horizon = TheGpu().MakeBuffer(16U, ring.size(), ring.data());

      std::vector<float>& c = bindings.constants;
      Append(c, camera.inverse);
      Append(c, {kLeft, kTop, kWidth, kHeight});
      Append(c, {kAcross, kDown, 1.0f / kAcross, 1.0f / kDown});
      Append(c, {kEye[0], kEye[1], kEye[2], 600.0f});
      Append(c, {0.5f, 0.6f, 0.62f, 1.5f});
      Append(c, {1.0f, 0.9f, 0.7f, 0.5f});
      Append(c, {0.3f, 0.35f, 0.45f, 0.6f});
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
      TheGpu().Dispatch(moho::kAtmosphereShaderSource, compute, march, kAcross, kDown);
      return terms;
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
