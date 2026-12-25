// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/terrain/water/CWaterShaderProperties.h"

#include <cmath>
#include <new>

#include "scfa/core/streams/BinaryReader.h"
#include "scfa/core/streams/BinaryWriter.h"
#include "moho/misc/ID3DDeviceResources.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/RD3DTextureResource.h"
#include "moho/render/textures/CD3DDynamicTextureSheet.h"

namespace
{
  void NormalizeVector3(
    float (&vector)[3]
  )
  {
    const float lengthSquared = (vector[0] * vector[0]) + (vector[1] * vector[1]) + (vector[2] * vector[2]);
    if (lengthSquared <= 0.0f) {
      return;
    }

    const float invLength = 1.0f / std::sqrt(lengthSquared);
    vector[0] *= invLength;
    vector[1] *= invLength;
    vector[2] *= invLength;
  }

  void WriteFloat(
    scfa::BinaryWriter& writer,
    const float value
  )
  {
    writer.Write(value);
  }

  void ReadFloat(
    scfa::BinaryReader& reader,
    float& value
  )
  {
    reader.ReadExact(value);
  }
} // namespace

namespace moho
{
  /**
   * Seeds default water-shader numeric lanes, initializes wave/cubemap/ramp texture path strings, clears cached texture
   * handles, and normalizes the two direction vectors used by wave projection.
   */
  CWaterShaderProperties::CWaterShaderProperties()
  {
    WaterShaderNumericState& state = mNumericState;
    state.mWaterColor[0] = 0.0f;
    state.mWaterColor[1] = 0.7f;
    state.mWaterColor[2] = 1.5f;
    state.mWaterLerp[0] = 0.064f;
    state.mWaterLerp[1] = 0.119f;
    state.mRefractionScale = 0.375f;
    state.mFresnelBias = 0.15f;
    state.mFresnelPower = 1.5f;
    state.mUnitReflectionAmount = 0.5f;
    state.mSkyReflectionAmount = 1.5f;
    state.mNormalRepeatRate[0] = 0.0009f;
    state.mNormalRepeatRate[1] = 0.009f;
    state.mNormalRepeatRate[2] = 0.05f;
    state.mNormalRepeatRate[3] = 0.5f;
    state.mSunShininess = 50.0f;
    state.mSunStrength = 10.0f;
    state.mSunDirection[0] = 0.1f;
    state.mSunDirection[1] = -0.967f;
    state.mSunDirection[2] = 0.253f;
    state.mSunColor[0] = 1.2f;
    state.mSunColor[1] = 0.7f;
    state.mSunColor[2] = 0.5f;
    state.mSunReflectionAmount = 5.0f;
    state.mSunGlow = 0.1f;

    // Both are stored pre-normalised: the sun direction becomes the stock unit
    // vector (0.0999, -0.9626, 0.2519) and the sun colour the stock warm tint
    // (0.8127, 0.4741, 0.3387), which is how the seeds above are recognisable
    // as the shipped map defaults at all.
    NormalizeVector3(state.mSunDirection);
    NormalizeVector3(state.mSunColor);

    state.mNormal1Movement[0] = 0.5f;
    state.mNormal1Movement[1] = -0.95f;
    state.mNormal2Movement[0] = 0.05f;
    state.mNormal2Movement[1] = -0.095f;
    state.mNormal3Movement[0] = 0.01f;
    state.mNormal3Movement[1] = 0.03f;
    state.mNormal4Movement[0] = 0.0005f;
    state.mNormal4Movement[1] = 0.0009f;

    for (auto& wave : mShaderNames) {
      wave.assign("/textures/engine/waves.dds");
    }
    mWaterCubemap.assign("/textures/engine/waterCubemap.dds");
    mWaterRamp.assign("/textures/engine/waterramp.dds");
  }

  /**
   * Constructs one water-shader payload from another instance, initializing
   * local string/shared-pointer lanes and then copying scalar + string state.
   */
  CWaterShaderProperties::CWaterShaderProperties(
    const CWaterShaderProperties& rhs
  )
  {
    copy(rhs);
  }

  /**
   * Releases resident texture handles, copies scalar shader lanes, and assigns
   * all shader/cubemap/ramp strings from `rhs`.
   */
  void CWaterShaderProperties::copy(
    const CWaterShaderProperties& rhs
  )
  {
    releaseTextures();

    mNumericState = rhs.mNumericState;

    for (std::size_t index = 0; index < 4u; ++index) {
      mShaderNames[index] = rhs.mShaderNames[index];
    }
    mWaterCubemap = rhs.mWaterCubemap;
    mWaterRamp = rhs.mWaterRamp;
  }

  /**
   * Persists one deterministic water-shader payload in the legacy terrain
   * archive order (float lanes + shader-name strings + ramp/cubemap paths).
   */
  void CWaterShaderProperties::Save(
    scfa::BinaryWriter& writer
  ) const
  {
    const WaterShaderNumericState& state = mNumericState;

    // Mirrors `Load`'s archive order exactly: the header floats, the two paths,
    // four more floats, then the wave entries.
    WriteFloat(writer, state.mWaterColor[0]);
    WriteFloat(writer, state.mWaterColor[1]);
    WriteFloat(writer, state.mWaterColor[2]);
    WriteFloat(writer, state.mWaterLerp[0]);
    WriteFloat(writer, state.mWaterLerp[1]);
    WriteFloat(writer, state.mRefractionScale);
    WriteFloat(writer, state.mFresnelBias);
    WriteFloat(writer, state.mFresnelPower);
    WriteFloat(writer, state.mUnitReflectionAmount);
    WriteFloat(writer, state.mSkyReflectionAmount);
    WriteFloat(writer, state.mSunShininess);
    WriteFloat(writer, state.mSunStrength);
    WriteFloat(writer, state.mSunDirection[0]);
    WriteFloat(writer, state.mSunDirection[1]);
    WriteFloat(writer, state.mSunDirection[2]);
    WriteFloat(writer, state.mSunColor[0]);
    WriteFloat(writer, state.mSunColor[1]);
    WriteFloat(writer, state.mSunColor[2]);
    WriteFloat(writer, state.mSunReflectionAmount);
    WriteFloat(writer, state.mSunGlow);

    writer.WriteString(mWaterCubemap);
    writer.WriteString(mWaterRamp);

    WriteFloat(writer, state.mNormalRepeatRate[0]);
    WriteFloat(writer, state.mNormalRepeatRate[1]);
    WriteFloat(writer, state.mNormalRepeatRate[2]);
    WriteFloat(writer, state.mNormalRepeatRate[3]);

    const float* const waveMovement[4] = {
      state.mNormal1Movement,
      state.mNormal2Movement,
      state.mNormal3Movement,
      state.mNormal4Movement,
    };
    for (std::size_t index = 0; index < 4u; ++index) {
      WriteFloat(writer, waveMovement[index][0]);
      WriteFloat(writer, waveMovement[index][1]);
      writer.WriteString(mShaderNames[index]);
    }
  }

  /**
   * Restores one water-shader payload from the legacy terrain archive lane,
   * including the interleaved `(float,float,string)` wave entries.
   */
  void CWaterShaderProperties::Load(
    const unsigned int version,
    scfa::BinaryReader& reader
  )
  {
    (void)version;

    WaterShaderNumericState& state = mNumericState;

    // Header: 20 floats, then the cubemap and ramp strings, then 4 floats, then
    // 4x { read, read, string } into the wave-texture lanes.
    //
    // The counts also match the on-disk map byte-for-byte: in SCMP_009.scmap the
    // water block is exactly 20 floats, then the two paths, then 4 floats, then
    // the interleaved wave entries - with the 13th..15th header floats forming a
    // unit vector (the sun direction), which pins the alignment independently.
    //
    // This previously read 19 then 3, starting one lane too late in each run.
    // Both shortfalls left the stream 4 bytes early at a string read, so the
    // following path picked up the tail of the preceding float: the water
    // cubemap loaded as "<2 junk bytes>(>/textures/environment/skycube_*.dds"
    // and the first wave texture as "\n<junk>#</textures/engine/waves.dds",
    // which is what the "Can't find texture" warnings were.
    ReadFloat(reader, state.mWaterColor[0]);
    ReadFloat(reader, state.mWaterColor[1]);
    ReadFloat(reader, state.mWaterColor[2]);
    ReadFloat(reader, state.mWaterLerp[0]);
    ReadFloat(reader, state.mWaterLerp[1]);
    ReadFloat(reader, state.mRefractionScale);
    ReadFloat(reader, state.mFresnelBias);
    ReadFloat(reader, state.mFresnelPower);
    ReadFloat(reader, state.mUnitReflectionAmount);
    ReadFloat(reader, state.mSkyReflectionAmount);
    ReadFloat(reader, state.mSunShininess);
    ReadFloat(reader, state.mSunStrength);
    ReadFloat(reader, state.mSunDirection[0]);
    ReadFloat(reader, state.mSunDirection[1]);
    ReadFloat(reader, state.mSunDirection[2]);
    ReadFloat(reader, state.mSunColor[0]);
    ReadFloat(reader, state.mSunColor[1]);
    ReadFloat(reader, state.mSunColor[2]);
    ReadFloat(reader, state.mSunReflectionAmount);
    ReadFloat(reader, state.mSunGlow);

    reader.ReadString(&mWaterCubemap);
    reader.ReadString(&mWaterRamp);

    ReadFloat(reader, state.mNormalRepeatRate[0]);
    ReadFloat(reader, state.mNormalRepeatRate[1]);
    ReadFloat(reader, state.mNormalRepeatRate[2]);
    ReadFloat(reader, state.mNormalRepeatRate[3]);

    float* const waveMovement[4] = {
      state.mNormal1Movement,
      state.mNormal2Movement,
      state.mNormal3Movement,
      state.mNormal4Movement,
    };
    for (std::size_t index = 0; index < 4u; ++index) {
      ReadFloat(reader, waveMovement[index][0]);
      ReadFloat(reader, waveMovement[index][1]);
      reader.ReadString(&mShaderNames[index]);
    }
  }

  /**
   * Resets the vtable pointer, calls releaseTextures() to atomically drop all six texture sheet reference counts, then
   * runs the eh_vector_destructor on mTextures[0..3] (no-op after releaseTextures zeroes all pi_ fields).
   */
  CWaterShaderProperties::~CWaterShaderProperties()
  {
    releaseTextures();

    // After releaseTextures() every mTextures entry is empty. The remaining
    // string members (mWaterRamp, mWaterCubemap, mShaderNames[]) require
    // explicit tidy to release any heap-allocated buffers.
    mWaterRamp.tidy();
    mWaterCubemap.tidy();
    for (auto& s : mShaderNames) {
      s.tidy();
    }
  }

  /**
   * Iterates mTextures[0..5] in order, zeroes the sheet pointer and atomically decrements the shared control block
   * use-count, calling dispose/destroy when the count reaches zero.
   */
  void CWaterShaderProperties::releaseTextures()
  {
    for (auto& entry : mTextures) {
      entry.reset();
    }
  }

  /**
   * Lazily resolves one water-ramp texture resource and caches its shared-owner lane at `mTextures[5]`, then returns
   * one retained shared texture-sheet handle to the caller.
   */
  std::shared_ptr<ID3DTextureSheet> CWaterShaderProperties::GetWaterRamp() const
  {
    if (mTextures[5].get() == nullptr) {
      if (CD3DDevice* const device = D3D_GetDevice(); device != nullptr) {
        if (ID3DDeviceResources* const resources = device->GetResources(); resources != nullptr) {
          ID3DDeviceResources::TextureResourceHandle loadedTexture{};
          resources->GetTexture(loadedTexture, mWaterRamp.c_str(), 0, true);

          mTextures[5] = loadedTexture;
        }
      }
    }

    return mTextures[5];
  }

  /**
   * Lazily resolves one water-cubemap texture and caches its shared-owner lane at `mTextures[4]`, then returns one
   * retained shared texture-sheet handle to the caller.
   */
  std::shared_ptr<ID3DTextureSheet> CWaterShaderProperties::GetCubeMap() const
  {
    if (mTextures[4].get() == nullptr) {
      if (CD3DDevice* const device = D3D_GetDevice(); device != nullptr) {
        if (ID3DDeviceResources* const resources = device->GetResources(); resources != nullptr) {
          ID3DDeviceResources::TextureResourceHandle loadedTexture{};
          resources->GetTexture(loadedTexture, mWaterCubemap.c_str(), 0, true);

          mTextures[4] = loadedTexture;
        }
      }
    }

    return mTextures[4];
  }

  /**
   * Lazily resolves one indexed normal-map texture from `mShaderNames[index]`, caches it in `mTextures[index]`, and
   * returns one retained shared texture sheet handle.
   */
  std::shared_ptr<ID3DTextureSheet> CWaterShaderProperties::GetNormalMap(
    const int index
  ) const
  {
    std::shared_ptr<ID3DTextureSheet>& cachedTexture = mTextures[index];
    if (cachedTexture.get() == nullptr) {
      if (CD3DDevice* const device = D3D_GetDevice(); device != nullptr) {
        if (ID3DDeviceResources* const resources = device->GetResources(); resources != nullptr) {
          ID3DDeviceResources::TextureResourceHandle loadedTexture{};
          resources->GetTexture(loadedTexture, mShaderNames[index].c_str(), 0, true);

          cachedTexture = loadedTexture;
        }
      }
    }

    return cachedTexture;
  }

} // namespace moho
