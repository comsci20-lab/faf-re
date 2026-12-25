// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A map file whose sizes say more than the file holds is refused before memory is taken for them (MapFileLimits.h).

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

#include "moho/sim/CBackgroundTaskControl.h"
#include "moho/sim/CWldMap.h"
#include "moho/sim/MapFileLimits.h"
#include "scfa/core/streams/BinaryReader.h"
#include "scfa/core/streams/MemBufferStream.h"

namespace
{
  using PrematureEOF = scfa::BinaryReader::PrematureEOF;

  /** The numbers given, then `more` zero bytes, as a stream. */
  std::unique_ptr<scfa::MemBufferStream> File(
    const std::vector<std::uint32_t>& numbers,
    const std::size_t more = 0
  )
  {
    std::vector<char> bytes(numbers.size() * sizeof(std::uint32_t) + more, 0);
    if (!numbers.empty()) {
      std::memcpy(bytes.data(), numbers.data(), numbers.size() * sizeof(std::uint32_t));
    }
    return std::make_unique<scfa::MemBufferStream>(scfa::CopyMemBuffer(bytes.data(), bytes.size()));
  }
} // namespace

TEST(
  MapFileLimits,
  SizesAreHeldAgainstTheFile
)
{
  const auto fits = [](const std::uint32_t width, const std::uint32_t height, const std::size_t bytes) {
    const auto stream = File({}, bytes);
    const scfa::BinaryReader reader(stream.get());
    try {
      moho::MAP_RequireSize(reader, width, height);
    } catch (const PrematureEOF&) {
      return false;
    }
    return moho::MAP_BytesLeft(reader) == bytes; // the reader is where it was
  };
  EXPECT_TRUE(fits(256, 256, 2u * 257u * 257u));
  EXPECT_FALSE(fits(256, 256, 2u * 257u * 257u - 1u));
  EXPECT_TRUE(fits(4096, 4096, 2u * 4097u * 4097u));
  EXPECT_FALSE(fits(4096, 4096, 100));
  EXPECT_FALSE(fits(0, 256, 1000));
  EXPECT_FALSE(fits(256, 0, 1000));
  // Products of these wrap in 32 bits, some to a small number.
  for (const std::uint32_t side : {0xFFFFFFFFu, 0x80000000u, 65535u, 65536u, moho::kMaxMapSide + 1u}) {
    EXPECT_FALSE(fits(side, side, 1000)) << side;
    EXPECT_FALSE(fits(side, 1, 1000)) << side;
  }
}

TEST(
  MapFileLimits,
  ASkyHasAsManyPartsAsItsIndicesReach
)
{
  EXPECT_TRUE(moho::MAP_IsSkyMesh(16, 6));
  EXPECT_TRUE(moho::MAP_IsSkyMesh(254, 257));
  EXPECT_FALSE(moho::MAP_IsSkyMesh(255, 256));
  EXPECT_FALSE(moho::MAP_IsSkyMesh(0, 6));
  EXPECT_FALSE(moho::MAP_IsSkyMesh(16, 0));
  EXPECT_FALSE(moho::MAP_IsSkyMesh(-1, -1));
  EXPECT_FALSE(moho::MAP_IsSkyMesh(0x7FFFFFFF, 0x7FFFFFFF));
}

TEST(
  MapFileLimits,
  ATinyTerrainFileTakesNoMemory
)
{
  for (const std::uint32_t side : {30000u, 65535u, 16384u, 0x7FFFFFFFu}) {
    // Version, width, height, height scale.
    const auto stream = File({0x38u, side, side, 0x3C000000u}, 64);
    scfa::BinaryReader reader(stream.get());
    const std::unique_ptr<moho::IWldTerrainRes> terrain(moho::WLD_CreateHeadlessTerrainRes());
    moho::CBackgroundTaskControl control{};
    EXPECT_THROW((void)terrain->Load(reader, nullptr, control), PrematureEOF) << side;
  }
}

TEST(
  MapFileLimits,
  APropCountIsHeldAgainstTheFile
)
{
  for (const std::uint32_t count : {0xFFFFFFFFu, 0x10000000u, 2000000u}) {
    const auto stream = File({count}, 200);
    scfa::BinaryReader reader(stream.get());
    const std::unique_ptr<moho::CWldProps> props(moho::WLD_CreateProps());
    moho::CBackgroundTaskControl control{};
    EXPECT_THROW((void)props->Load(reader, control), PrematureEOF) << count;
    EXPECT_TRUE(props->mEntries.empty());
  }
}
