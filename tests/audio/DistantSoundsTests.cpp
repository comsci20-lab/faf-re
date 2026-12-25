// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "moho/audio/AudioEngine.h"

namespace
{
  class FakeCue final : public moho::IXACTCue
  {
  public:
    std::int32_t __stdcall Play() override
    {
      return 0;
    }
    void __stdcall Stop(
      std::int32_t
    ) override
    {}
    std::int32_t __stdcall GetState(
      std::int32_t* const outState
    ) override
    {
      if (outState != nullptr) {
        *outState = 0;
      }
      return 0;
    }
    std::int32_t __stdcall Destroy() override
    {
      return 0;
    }
    void __stdcall Reserved10() override {}
    void __stdcall Reserved14() override {}
    void __stdcall Reserved18() override {}
    void __stdcall Reserved1C() override {}

    std::int32_t __stdcall SetMatrixCoefficients(
      const std::uint32_t srcChannelCount,
      const std::uint32_t dstChannelCount,
      const float* const coefficients
    ) override
    {
      mSrcChannels = srcChannelCount;
      mDstChannels = dstChannelCount;
      const std::size_t count = static_cast<std::size_t>(srcChannelCount) * static_cast<std::size_t>(dstChannelCount);
      mMatrix.assign(coefficients, coefficients + count);
      return 0;
    }

    std::uint16_t __stdcall GetVariableIndex(
      const char* const name
    ) override
    {
      if (std::strcmp(name, "Distance") == 0) {
        return 1u;
      }
      if (std::strcmp(name, "DopplerPitchScalar") == 0) {
        return 2u;
      }
      if (std::strcmp(name, "OrientationAngle") == 0) {
        return 3u;
      }
      return 0xFFFFu;
    }

    std::int32_t __stdcall SetVariable(
      const std::uint16_t index,
      const float value
    ) override
    {
      mVariables[index] = value;
      return 0;
    }

    std::uint32_t mSrcChannels = 0;
    std::uint32_t mDstChannels = 0;
    std::vector<float> mMatrix;
    std::map<std::uint16_t, float> mVariables;
  };
} // namespace

TEST(
  DistantSoundsTests,
  DefaultConVarIsDisabled
)
{
  EXPECT_FLOAT_EQ(moho::snd_DistantSounds, 0.0f);
}

TEST(
  DistantSoundsTests,
  GainCurveFloorsAtConfiguredMinimum
)
{
  EXPECT_FLOAT_EQ(moho::SND_ComputeDistantSoundGain(0.0f, 0.5f), 1.0f);
  EXPECT_FLOAT_EQ(moho::SND_ComputeDistantSoundGain(50.0f, 0.5f), 1.0f);
  EXPECT_NEAR(moho::SND_ComputeDistantSoundGain(175.0f, 0.5f), 0.75f, 1e-5f);
  EXPECT_FLOAT_EQ(moho::SND_ComputeDistantSoundGain(300.0f, 0.5f), 0.5f);
  EXPECT_FLOAT_EQ(moho::SND_ComputeDistantSoundGain(2500.0f, 0.5f), 0.5f);

  EXPECT_FLOAT_EQ(moho::SND_ComputeDistantSoundGain(2500.0f, 0.25f), 0.25f);
  EXPECT_FLOAT_EQ(moho::SND_ComputeDistantSoundGain(2500.0f, 1.0f), 1.0f);
  EXPECT_FLOAT_EQ(moho::SND_ComputeDistantSoundGain(2500.0f, 1.5f), 1.0f);
}

TEST(
  DistantSoundsTests,
  Apply3DSettingsRetailPassesRawDistanceAndMatrix
)
{
  std::array<float, 2> coeffs{0.8f, 0.2f};
  moho::Audio3DDspSettings settings{};
  settings.mMatrixCoefficients = coeffs.data();
  settings.mSrcChannelCount = 1u;
  settings.mDstChannelCount = 2u;
  settings.mEmitterToListenerDistance = 600.0f;
  settings.mDopplerFactor = 1.0f;
  settings.mEmitterToListenerAngle = 0.0f;

  FakeCue cue;
  EXPECT_EQ(moho::SND_Apply3DSettingsToCue(&settings, &cue, 0.0f), 0);
  ASSERT_EQ(cue.mMatrix.size(), 2u);
  EXPECT_FLOAT_EQ(cue.mMatrix[0], 0.8f);
  EXPECT_FLOAT_EQ(cue.mMatrix[1], 0.2f);
  EXPECT_FLOAT_EQ(cue.mVariables[1u], 600.0f);
}

TEST(
  DistantSoundsTests,
  Apply3DSettingsDistantFloorsMatrixAtConfiguredMinAndZeroesXactDistance
)
{
  std::array<float, 2> coeffs{0.8f, 0.2f};
  moho::Audio3DDspSettings settings{};
  settings.mMatrixCoefficients = coeffs.data();
  settings.mSrcChannelCount = 1u;
  settings.mDstChannelCount = 2u;
  settings.mEmitterToListenerDistance = 600.0f;
  settings.mDopplerFactor = 1.0f;
  settings.mEmitterToListenerAngle = 0.0f;

  FakeCue cue;
  EXPECT_EQ(moho::SND_Apply3DSettingsToCue(&settings, &cue, 0.5f), 0);
  ASSERT_EQ(cue.mMatrix.size(), 2u);
  EXPECT_FLOAT_EQ(cue.mMatrix[0], 0.4f);
  EXPECT_FLOAT_EQ(cue.mMatrix[1], 0.1f);
  EXPECT_FLOAT_EQ(cue.mVariables[1u], 0.0f);

  FakeCue cueLow;
  EXPECT_EQ(moho::SND_Apply3DSettingsToCue(&settings, &cueLow, 0.25f), 0);
  ASSERT_EQ(cueLow.mMatrix.size(), 2u);
  EXPECT_FLOAT_EQ(cueLow.mMatrix[0], 0.2f);
  EXPECT_FLOAT_EQ(cueLow.mMatrix[1], 0.05f);
  EXPECT_FLOAT_EQ(cueLow.mVariables[1u], 0.0f);
}
