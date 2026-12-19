// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "CRandomStream.h"
#include "legacy/math/X87Math.h"

#include <cmath>
#include <typeinfo>

#include "scfa/core/algorithms/MD5.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Global.h"

scfa::RType* moho::CMersenneTwister::sType = nullptr;
scfa::RType* moho::CRandomStream::sType = nullptr;

namespace moho
{
  namespace
  {
    constexpr std::uint32_t kTwistMiddle = 0x18D; // 397
    constexpr std::uint32_t kTwistSplit = 0x0E3;  // 227
    constexpr std::uint32_t kLow31Mask = 0x7FFFFFFFu;
    constexpr std::uint32_t kSeedFactor = 0x6C078965u;
    constexpr std::uint32_t kTemperMaskB = 0xFF3A58ADu;
    constexpr std::uint32_t kTemperMaskC = 0xFFFFDF8Cu;
    constexpr std::uint32_t kTwistMagTable[2] = {0u, 0x9908B0DFu};
    constexpr double kInvTwoTo32 = 2.3283064365386962890625e-10; // 1 / 2^32

    // One rounding in double lands on a different float often enough to move a
    // gaussian sample, and with it the sim checksum.
    [[nodiscard]] float NextSignedUnit(
      CRandomStream& stream
    ) noexcept
    {
      constexpr float kInvTwoTo31f = 4.656612873077392578125e-10f;
      const std::uint32_t value = stream.twister.NextUInt32();
      const float scaled = static_cast<float>(value) * kInvTwoTo31f;
      return scaled - 1.0f;
    }

    [[nodiscard]] const scfa::RRef& NullOwnerRef()
    {
      static const scfa::RRef kNullOwner{nullptr, nullptr};
      return kNullOwner;
    }

  } // namespace

  /**
   * Seeds MT state from caller seed.
   */
  CMersenneTwister::CMersenneTwister(
    const std::uint32_t seed
  ) noexcept
  {
    Seed(seed);
  }

  /**
   * Seeds MT state from a 32-bit seed and immediately shuffles it.
   */
  void CMersenneTwister::Seed(
    const std::uint32_t seed
  ) noexcept
  {
    state[0] = seed;
    for (std::uint32_t i = 1; i < kStateWordCount; ++i) {
      const std::uint32_t prev = state[i - 1];
      state[i] = ((prev >> 30) ^ prev) * kSeedFactor + i;
    }

    k = kStateWordCount;
    ShuffleState();
  }

  /**
   * Twists the 624-word MT block and resets extraction index to zero.
   */
  void CMersenneTwister::ShuffleState() noexcept
  {
    std::uint32_t i = 0;
    for (; i < kTwistSplit; ++i) {
      const std::uint32_t mixed = ((state[i + 1] ^ state[i]) & kLow31Mask) ^ state[i];
      state[i] = (mixed >> 1) ^ kTwistMagTable[mixed & 1u] ^ state[i + kTwistMiddle];
    }

    for (; i < (kStateWordCount - 1); ++i) {
      const std::uint32_t mixed = ((state[i + 1] ^ state[i]) & kLow31Mask) ^ state[i];
      state[i] = (mixed >> 1) ^ kTwistMagTable[mixed & 1u] ^ state[i - kTwistSplit];
    }

    const std::uint32_t tailMixed = ((state[0] ^ state[kStateWordCount - 1]) & kLow31Mask) ^ state[kStateWordCount - 1];
    state[kStateWordCount - 1] = (tailMixed >> 1) ^ kTwistMagTable[tailMixed & 1u] ^ state[kTwistMiddle - 1];
    k = 0;
  }

  /**
   * Returns one tempered MT sample and auto-shuffles when index is exhausted.
   */
  std::uint32_t CMersenneTwister::NextUInt32() noexcept
  {
    if (k >= kStateWordCount) {
      ShuffleState();
    }

    std::uint32_t value = state[k++];
    value ^= (value >> 11);
    value ^= (value & kTemperMaskB) << 7;
    value ^= (value & kTemperMaskC) << 15;
    return (value >> 18) ^ value;
  }

  float CMersenneTwister::ToUnitFloat(
    const std::uint32_t value
  ) noexcept
  {
    return static_cast<float>(static_cast<double>(value) * kInvTwoTo32);
  }

  /**
   * Appends MT state words to MD5 (excludes extraction position lane).
   */
  void CMersenneTwister::Checksum(
    scfa::MD5Context& md5
  ) const
  {
    md5.Update(state, sizeof(state));
  }

  /**
   * Reads the full MT state vector and extraction position from archive.
   */
  void CMersenneTwister::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    for (std::uint32_t i = 0; i < kStateWordCount; ++i) {
      archive->ReadUInt(&state[i]);
    }

    int pos = 0;
    archive->ReadInt(&pos);
    k = static_cast<std::uint32_t>(pos);
  }

  /**
   * Writes the full MT state vector and extraction position to archive.
   */
  void CMersenneTwister::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    for (std::uint32_t i = 0; i < kStateWordCount; ++i) {
      archive->WriteUInt(state[i]);
    }

    archive->WriteInt(static_cast<int>(k));
  }

  /**
   * Seeds twister state from caller seed and clears cached Marsaglia-pair flag.
   */
  CRandomStream::CRandomStream(
    const std::uint32_t seed
  ) noexcept
  {
    twister.Seed(seed);
    hasMarsagliaPair = 0;
  }

  /**
   * Returns one uniform random sample in [0,1) from the embedded twister.
   */
  float CRandomStream::FRand() noexcept
  {
    return static_cast<float>(static_cast<double>(twister.NextUInt32()) * kInvTwoTo32);
  }

  /**
   * Returns one uniform random sample in [lower, upper) from the embedded twister.
   */
  float CRandomStream::FRand(
    const float lower,
    const float upper
  ) noexcept
  {
    // x87 under 24-bit precision: range rounded, range * word rounded once,
    // the 2^-32 scale exact, the sum rounded, all with the extended exponent.
    const std::uint32_t word = twister.NextUInt32();
    return fa::TwisterWordInRange(lower, upper, word);
  }

  /**
   * Appends deterministic RNG state and gaussian-cache lanes into MD5.
   */
  void CRandomStream::Checksum(
    scfa::MD5Context& md5
  ) const
  {
    md5.Update(twister.state, sizeof(twister.state));
    md5.Update(&hasMarsagliaPair, sizeof(hasMarsagliaPair));
    if (hasMarsagliaPair) {
      md5.Update(&marsagliaPair, sizeof(marsagliaPair));
    }
  }

  /**
   * Seeds the twister with the MT19937 reference seed 5489 and clears the
   * cached Marsaglia pair. The reflection NewRef/CtrRef thunks inline it.
   */
  CRandomStream::CRandomStream() noexcept
  {
    twister.Seed(kDefaultSeed);
    hasMarsagliaPair = 0;
  }

  /**
   * Generates a standard-normal random value using Marsaglia polar method
   * with one-value cache in `marsagliaPair/hasMarsagliaPair`.
   */
  float CRandomStream::FRandGaussian() noexcept
  {
    if (hasMarsagliaPair != 0) {
      hasMarsagliaPair = 0;
      return marsagliaPair;
    }

    float x = 0.0f;
    float y = 0.0f;
    float radiusSquared = 1.0f;
    do {
      x = NextSignedUnit(*this);
      y = NextSignedUnit(*this);
      radiusSquared = x * x + y * y;
    } while (radiusSquared >= 1.0f);

    // The CRT's double `log` rounded to float picks the neighbouring float
    // whenever the two approximations straddle a float midpoint, so the log
    // goes through the same `fyl2x` the engine runs.
    const float scale = std::sqrt((-2.0f * fa::IntrinsicLn(radiusSquared)) / radiusSquared);
    hasMarsagliaPair = 1;
    marsagliaPair = y * scale;
    return x * scale;
  }

  /**
   * Deserializes the embedded MT state, cached gaussian sample, and cache flag.
   */
  void CRandomStream::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->Read(scfa::RTypeOf<CMersenneTwister>(), &twister, NullOwnerRef());
    archive->ReadFloat(&marsagliaPair);
    archive->ReadBool(&hasMarsagliaPair);
  }

  /**
   * Serializes the embedded MT state, cached gaussian sample, and cache flag.
   */
  void CRandomStream::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    archive->Write(scfa::RTypeOf<CMersenneTwister>(), &twister, NullOwnerRef());
    archive->WriteFloat(marsagliaPair);
    archive->WriteBool(hasMarsagliaPair);
  }
} // namespace moho

namespace moho
{
  struct CRandomStreamSerializer : scfa::SerSaveLoadHelper<CRandomStream>
  {};
} // namespace moho

namespace
{
  moho::CRandomStreamSerializer gCRandomStreamSerializer;
} // namespace

namespace moho
{
  struct CMersenneTwisterSerializer : scfa::SerSaveLoadHelper<CMersenneTwister>
  {};
} // namespace moho

namespace
{
  moho::CMersenneTwisterSerializer gCMersenneTwisterSerializer;
} // namespace
