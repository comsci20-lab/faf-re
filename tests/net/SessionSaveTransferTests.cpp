// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// A multiplayer save passed over the lobby link to a player who hasn't got it (moho/net/SessionSave.cpp, issue #576):
// a host and a player in one process, their lobby messages carried through a queue. The player asks for windows of
// pieces, the host sends them, and the player keeps only a file that unpacks as a multiplayer save.

#include "moho/net/SessionSave.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace moho;

namespace
{
  constexpr std::int32_t kHost = 1;
  constexpr std::int32_t kPlayer = 2;
  constexpr const char* kId = "00112233445566778899aabbccddeeff";

  struct SMessage
  {
    std::int32_t to;
    std::vector<char> bytes;
  };

  std::deque<SMessage> sQueue;
  std::string sFolder;
  std::size_t sChunks = 0;
  std::size_t sMostInFlight = 0;

  bool QueueSend(
    const std::int32_t uid,
    const char* const payload,
    const std::size_t size
  )
  {
    sQueue.push_back({uid, std::vector<char>(payload, payload + size)});
    if (size > 0u && static_cast<std::uint8_t>(payload[0]) == kLobbySaveChunk) {
      ++sChunks;
    }
    std::size_t inFlight = 0;
    for (const SMessage& message : sQueue) {
      inFlight += !message.bytes.empty() && static_cast<std::uint8_t>(message.bytes[0]) == kLobbySaveChunk ? 1u : 0u;
    }
    sMostInFlight = std::max(sMostInFlight, inFlight);
    return true;
  }

  std::string Folder()
  {
    return sFolder;
  }

  /// Delivers queued messages until none is left; each side sees its own save folder.
  void Pump(
    const std::string& hostFolder,
    const std::string& playerFolder
  )
  {
    for (int guard = 0; !sQueue.empty() && guard < 100000; ++guard) {
      SMessage message = std::move(sQueue.front());
      sQueue.pop_front();
      sFolder = message.to == kHost ? hostFolder : playerFolder;
      SESSIONSAVE_LobbyReceive(message.to == kHost ? kPlayer : kHost, message.bytes.data(), message.bytes.size());
    }
  }

  class SessionSaveTransfer : public ::testing::Test
  {
  protected:
    void SetUp() override
    {
      const auto root = std::filesystem::temp_directory_path() /
        ("scfa_mpsave_transfer_" + std::to_string(::testing::UnitTest::GetInstance()->random_seed()) + "_" +
         ::testing::UnitTest::GetInstance()->current_test_info()->name());
      std::filesystem::remove_all(root);
      mHost = (root / "host").string();
      mPlayer = (root / "player").string();
      std::filesystem::create_directories(mHost);
      std::filesystem::create_directories(mPlayer);
      mRoot = root;
      sQueue.clear();
      sChunks = 0;
      sMostInFlight = 0;
      gSessionSaveLobbySend = &QueueSend;
      gSessionSaveFolder = &Folder;
      SESSIONSAVE_LobbyClosed();
    }

    void TearDown() override
    {
      SESSIONSAVE_LobbyClosed();
      gSessionSaveLobbySend = nullptr;
      gSessionSaveFolder = nullptr;
      std::error_code ignored;
      std::filesystem::remove_all(mRoot, ignored);
    }

    std::filesystem::path mRoot;
    std::string mHost;
    std::string mPlayer;
  };
} // namespace

TEST_F(
  SessionSaveTransfer,
  AHostWithoutTheSaveSaysSo
)
{
  sFolder = mPlayer;
  std::string why;
  ASSERT_TRUE(SESSIONSAVE_StartFetch(kHost, kId, why)) << why;
  EXPECT_EQ(SESSIONSAVE_FetchState().phase, "fetching");
  Pump(mHost, mPlayer);
  const SSaveFetchState state = SESSIONSAVE_FetchState();
  EXPECT_EQ(state.phase, "failed");
  EXPECT_NE(state.text.find("hasn't got it"), std::string::npos) << state.text;
  EXPECT_EQ(sChunks, 0u);
}

TEST_F(
  SessionSaveTransfer,
  ABadIdIsRefusedBeforeAnythingIsSent
)
{
  std::string why;
  EXPECT_FALSE(SESSIONSAVE_StartFetch(kHost, "not an id", why));
  EXPECT_FALSE(why.empty());
  EXPECT_TRUE(sQueue.empty());
}

TEST_F(
  SessionSaveTransfer,
  NoLobbyNoFetch
)
{
  gSessionSaveLobbySend = nullptr;
  std::string why;
  EXPECT_FALSE(SESSIONSAVE_StartFetch(kHost, kId, why));
  EXPECT_FALSE(why.empty());
}

TEST_F(
  SessionSaveTransfer,
  PiecesComeInWindowsAndADamagedFileIsNotKept
)
{
  // The host's file: a multiplayer save header that names the save, then bytes that don't unpack. SESSIONSAVE_ReadInfo
  // reads only the header, so the host finds and sends it; the player has to refuse it after the last piece.
  std::vector<char> file;
  auto raw = [&](const void* p, const std::size_t n) {
    const char* c = static_cast<const char*>(p);
    file.insert(file.end(), c, c + n);
  };
  auto u32 = [&](const std::uint32_t v) {
    raw(&v, sizeof(v));
  };
  auto str = [&](const std::string& s) {
    u32(static_cast<std::uint32_t>(s.size()));
    raw(s.data(), s.size());
  };
  std::vector<char> info;
  {
    std::vector<char> keep;
    keep.swap(file);
    const std::uint8_t id[16] = {
      0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff
    };
    raw(id, sizeof(id));
    u32(30);  // dispatch beat
    u32(30);  // sim beat
    u32(300); // tick
    const std::uint8_t checksum[16] = {};
    raw(checksum, sizeof(checksum));
    u32(0); // checksum beat
    str("test/64");
    const std::int64_t when = 1;
    raw(&when, sizeof(when));
    str("SCMP_009");
    str("SCMP_009");
    str("Host");
    u32(0); // players
    info.swap(file);
    file.swap(keep);
  }
  raw("SCFAMPS1", 8);
  u32(1);
  u32(static_cast<std::uint32_t>(info.size()));
  raw(info.data(), info.size());
  // Far more than one window of pieces, so the player has to ask again.
  file.resize(file.size() + 1300000u, 'x');
  {
    std::ofstream out(std::filesystem::path(mHost) / "MP_test.scfamp", std::ios::binary);
    out.write(file.data(), static_cast<std::streamsize>(file.size()));
  }
  SMultiplayerSaveInfo read;
  ASSERT_TRUE(SESSIONSAVE_ReadInfo((std::filesystem::path(mHost) / "MP_test.scfamp").string(), read));

  sFolder = mPlayer;
  std::string why;
  ASSERT_TRUE(SESSIONSAVE_StartFetch(kHost, kId, why)) << why;
  Pump(mHost, mPlayer);

  const SSaveFetchState state = SESSIONSAVE_FetchState();
  EXPECT_EQ(state.total, file.size());
  EXPECT_EQ(state.phase, "failed");
  EXPECT_NE(state.text.find("damaged"), std::string::npos) << state.text;
  // 60,000-byte pieces, at most 8 on the way at once.
  EXPECT_EQ(sChunks, (file.size() + 59999u) / 60000u);
  EXPECT_LE(sMostInFlight, 8u);
  EXPECT_GT(sChunks, 8u);
  // Nothing was kept: the player's folder has no save, not even a half-written one.
  std::size_t kept = 0;
  for (const auto& entry : std::filesystem::directory_iterator(mPlayer)) {
    (void)entry;
    ++kept;
  }
  EXPECT_EQ(kept, 0u);
}

// A restore's lobby numbers command sources by slot; the restore puts them back in the saved numbering by name
// (SESSIONSAVE_SavedSourceNumbers, issue #580).
namespace
{
  std::vector<SMultiplayerSavePlayer> FourSaved(
    const bool bConnected
  )
  {
    std::vector<SMultiplayerSavePlayer> players(4);
    const char* const names[] = {"A", "B", "C", "D"};
    for (int index = 0; index < 4; ++index) {
      players[static_cast<std::size_t>(index)].name = names[index];
      players[static_cast<std::size_t>(index)].army = index;
      players[static_cast<std::size_t>(index)].sourceIndex = index;
    }
    players[1].connected = bConnected;
    return players;
  }
} // namespace

TEST(
  SessionSaveSourceNumbers,
  EveryoneBackKeepsTheLobbyNumbers
)
{
  std::vector<std::uint32_t> empty;
  const auto toSaved = SESSIONSAVE_SavedSourceNumbers(FourSaved(true), {"A", "B", "C", "D"}, {}, empty);
  EXPECT_EQ(toSaved, (std::vector<std::uint32_t>{0, 1, 2, 3}));
  EXPECT_TRUE(empty.empty());
}

TEST(
  SessionSaveSourceNumbers,
  ADroppedSeatLeftEmptyKeepsItsNumberForNobody
)
{
  // B dropped before the save and nobody took the seat: the lobby has three sources, C and D would move down a number.
  std::vector<std::uint32_t> empty;
  const auto toSaved = SESSIONSAVE_SavedSourceNumbers(FourSaved(false), {"A", "C", "D"}, {}, empty);
  EXPECT_EQ(toSaved, (std::vector<std::uint32_t>{0, 2, 3}));
  EXPECT_EQ(empty, (std::vector<std::uint32_t>{1}));
}

TEST(
  SessionSaveSourceNumbers,
  SomeoneElseInADroppedSeatGetsItsNumber
)
{
  std::vector<std::uint32_t> empty;
  const auto toSaved = SESSIONSAVE_SavedSourceNumbers(FourSaved(false), {"A", "E", "C", "D"}, {{"B", "E"}}, empty);
  EXPECT_EQ(toSaved, (std::vector<std::uint32_t>{0, 1, 2, 3}));
  EXPECT_TRUE(empty.empty());
}

TEST(
  SessionSaveSourceNumbers,
  APlayerConnectedAtTheSaveMustBeThere
)
{
  std::vector<std::uint32_t> empty;
  EXPECT_THROW((void)SESSIONSAVE_SavedSourceNumbers(FourSaved(true), {"A", "C", "D"}, {}, empty), std::runtime_error);
}

TEST(
  SessionSaveSourceNumbers,
  SlotOrderDoesNotMatterAndNewObserversComeLast
)
{
  std::vector<std::uint32_t> empty;
  const auto toSaved = SESSIONSAVE_SavedSourceNumbers(FourSaved(true), {"C", "A", "Watcher", "D", "B"}, {}, empty);
  EXPECT_EQ(toSaved, (std::vector<std::uint32_t>{2, 0, 4, 3, 1}));
  EXPECT_TRUE(empty.empty());
}

TEST(
  SessionSaveSourceNumbers,
  ASavedNumberOutOfRangeOrTakenTwiceIsRefused
)
{
  std::vector<std::uint32_t> empty;
  auto players = FourSaved(true);
  players[3].sourceIndex = 1000000;
  EXPECT_THROW((void)SESSIONSAVE_SavedSourceNumbers(players, {"A", "B", "C", "D"}, {}, empty), std::runtime_error);
  players[3].sourceIndex = 1;
  EXPECT_THROW((void)SESSIONSAVE_SavedSourceNumbers(players, {"A", "B", "C", "D"}, {}, empty), std::runtime_error);
}
