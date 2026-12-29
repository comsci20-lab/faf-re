// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The compact form of the lobby's reference games (headless/SimSpeedCompact.h, issue #779) against the games
// themselves: the same speeds, chances and times for any PCs, a range that always holds the true value, and the
// reference file in use whenever the compact one can't be. After a change of data/scfa/simspeed/reference.txt or of
// the format, run this program with SCFA_SIMSPEED_WRITE=1 set: it writes data/scfa/simspeed/reference.bin anew.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "headless/SimSpeedCompact.h"

namespace
{
  using namespace scfa::headless;

  [[nodiscard]] std::string FileBytes(
    const std::string& name
  )
  {
    std::ifstream in(std::string(SCFA_SIMSPEED_DATA) + "/" + name, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
  }

  /** The shipped reference games, with the line ends the repository has them in. */
  [[nodiscard]] const std::string& ShippedText()
  {
    static const std::string text = [] {
      std::string all = FileBytes("reference.txt");
      std::erase(all, '\r');
      return all;
    }();
    return text;
  }

  [[nodiscard]] double Unit(
    std::mt19937& random
  )
  {
    return static_cast<double>(random()) / 4294967296.0;
  }

  /** A made-up reference file: `games` games whose beats rise with their units, with noise, spikes and still spells. */
  [[nodiscard]] std::string MadeUpText(
    const unsigned seed,
    const int games
  )
  {
    std::mt19937 random(seed);
    std::string text = "scfa-simspeed-reference 1\n";
    for (int g = 0; g < games; ++g) {
      const int beats = 100 + static_cast<int>(Unit(random) * (g % 4 == 0 ? 300.0 : 5000.0));
      const int samples = (beats + 9) / 10;
      text += "replay " + std::to_string(g + 1) + " " + std::to_string(1 + random() % 16) + " " +
        std::to_string(random() % 2) + " " + std::to_string(256 << (random() % 4)) + " 1000 10 " +
        std::to_string(beats) + "\n";
      std::string units = "u ";
      std::string heap = "h ";
      const double most = 100.0 + 7000.0 * Unit(random);
      for (int j = 0; j < samples; ++j) {
        units += (j == 0 ? "" : ",") + std::to_string(static_cast<int>(most * (j + Unit(random)) / samples));
        heap += (j == 0 ? "" : ",") + std::to_string(20000 + 40 * j);
      }
      std::string collected; // each the beats since the one before
      const int every = 3 + static_cast<int>(random() % 90);
      for (int t = every - 1; t < beats; t += every) {
        collected += (collected.empty() ? "c " : ",") + std::to_string(every);
      }
      std::string ratios = "r ";
      double level = 0.0;
      for (int t = 0; t < beats; ++t) {
        level = 0.97 * level + 0.3 * (Unit(random) - 0.5);
        // The file's own scale: two characters, 90 to the first, "Q$" is 1.0 and 200 steps a doubling.
        const double doublings = level + (random() % 97 == 0 ? 3.0 : 0.0);
        const int code = std::clamp(static_cast<int>(std::lround(4050.0 + 200.0 * doublings)), 0, 8099);
        ratios += static_cast<char>('$' + code / 90);
        ratios += static_cast<char>('$' + code % 90);
      }
      text += units + "\n" + heap + "\n" + (collected.empty() ? "" : collected + "\n") + ratios + "\n";
    }
    return text;
  }

  /** A PC's curve: `level` ms at 5,000 units, its own bend, `steps` measured, collections `gc` times the usual. */
  [[nodiscard]] SProbeCurve MadeUpCurve(
    std::mt19937& random,
    const double level,
    const int steps,
    const double gc = 1.0
  )
  {
    SProbeCurve curve;
    constexpr int kUnits[] = {510, 1510, 3010, 5010, 8010};
    const double power = 0.4 + 1.2 * Unit(random);
    for (int i = 0; i < steps; ++i) {
      const double ms = level * std::pow(kUnits[i] / 5000.0, power) * (0.8 + 0.4 * Unit(random));
      curve.steps.push_back({kUnits[i], ms, ms, ms});
    }
    curve.gcBaseMs = 20.0 * gc * Unit(random);
    curve.gcMsPerByte = 2.0e-6 * gc * Unit(random);
    return curve;
  }

  /** Everything that must be the same; the p99 beat and the game time per real time are estimates. */
  void ExpectSame(
    const SSimSpeedPrediction& full,
    const SSimSpeedPrediction& compact
  )
  {
    EXPECT_EQ(full.speed, compact.speed);
    EXPECT_EQ(full.lowest, compact.lowest);
    EXPECT_EQ(full.share, compact.share);
    EXPECT_EQ(full.fromMinute, compact.fromMinute);
    EXPECT_EQ(full.toMinute, compact.toMinute);
    EXPECT_EQ(full.belowShare, compact.belowShare);
    EXPECT_EQ(full.slowAt, compact.slowAt);
    EXPECT_EQ(full.beyond, compact.beyond);
    EXPECT_TRUE(std::isfinite(compact.p99Ms));
    EXPECT_TRUE(std::isfinite(compact.throughput));
  }

  void ExpectSame(
    const SSimSpeedGamePrediction& full,
    const SSimSpeedGamePrediction& compact
  )
  {
    EXPECT_EQ(full.references, compact.references);
    EXPECT_EQ(full.games, compact.games);
    ASSERT_EQ(full.players.size(), compact.players.size());
    for (std::size_t i = 0; i < full.players.size(); ++i) {
      ExpectSame(full.players[i], compact.players[i]);
    }
    ExpectSame(full.game, compact.game);
  }

  struct SLobbies
  {
    int count = 0;
    int leastPlayers = 1;
    int mostPlayers = 1;
    double gc = 1.0; // the collections' cost, times the usual
  };

  /** How far the estimated figures were off, over all players and lobbies compared. */
  struct SEstimateErrors
  {
    std::vector<double> p99; // share of the true figure
    std::vector<double> throughput;

    void Add(
      const SSimSpeedPrediction& full,
      const SSimSpeedPrediction& compact
    )
    {
      if (full.p99Ms > 0.0) {
        p99.push_back(std::abs(compact.p99Ms / full.p99Ms - 1.0));
        throughput.push_back(std::abs(compact.throughput - full.throughput));
      }
    }
  };

  /** Lobbies of PCs around and past the point where games begin to slow, from the compact file `bytes` of `text`. */
  void CompareLobbies(
    const std::string& text,
    const std::string& bytes,
    const unsigned seed,
    const SLobbies& lobbies,
    SEstimateErrors* const errors = nullptr
  )
  {
    std::vector<SSimSpeedReference> games;
    ASSERT_TRUE(SIMSPEED_ParseReferences(text, games));
    SSimSpeedCompact compact;
    ASSERT_TRUE(SIMSPEED_ReadCompact(bytes, compact));
    ASSERT_EQ(compact.games.size(), games.size());
    SimSpeedOriginals originals(text);
    std::mt19937 random(seed);
    const int span = lobbies.mostPlayers - lobbies.leastPlayers + 1;
    for (int i = 0; i < lobbies.count; ++i) {
      SCOPED_TRACE("lobby " + std::to_string(i));
      std::vector<SProbeCurve> curves;
      for (int p = lobbies.leastPlayers + static_cast<int>(random() % span); p > 0; --p) {
        // Some probes ended early, after three steps.
        const double level = 10.0 * std::pow(2.0, 5.0 * Unit(random));
        curves.push_back(MadeUpCurve(random, level, i % 3 == 0 ? 3 : 5, lobbies.gc));
      }
      std::vector<const SProbeCurve*> pcs;
      for (const SProbeCurve& curve : curves) {
        pcs.push_back(&curve);
      }
      if (i % 4 == 1) {
        pcs.push_back(nullptr); // a player without a curve
      }
      SSimSpeedGame ask;
      ask.players = 1 + static_cast<int>(random() % 16);
      ask.ai = random() % 2 != 0;
      ask.mapSize = 256 << (random() % 4);
      ask.requested = i % 5 == 0 ? static_cast<int>(random() % 21) - 10 : 0;
      const SSimSpeedGamePrediction full = SIMSPEED_Predict(games, pcs, ask);
      const SSimSpeedGamePrediction got = SIMSPEED_PredictCompact(compact, originals, pcs, ask);
      ExpectSame(full, got);
      if (errors != nullptr) {
        for (std::size_t p = 0; p < full.players.size(); ++p) {
          errors->Add(full.players[p], got.players[p]);
        }
        errors->Add(full.game, got.game);
      }

      // The range the compact form gives holds the time the game holds for 100 beats.
      const std::size_t g = random() % games.size();
      const SSimSpeedReference& game = games[g];
      const SimSpeedCurve line(curves[0]);
      std::vector<double> window;
      std::vector<double> medians;
      double held = 0.0;
      for (std::size_t t = 0; t < game.ratio.size(); ++t) {
        const std::size_t j = std::min(t / static_cast<std::size_t>(game.loadEvery), game.units.size() - 1);
        double ms = static_cast<double>(game.ratio[t]) * line(game.units[j]);
        if (game.collected[t] != 0u) {
          ms += line.Collection(static_cast<double>(game.heapKb[j]) * 1024.0);
        }
        window.push_back(ms);
        const std::size_t size = std::min<std::size_t>(window.size(), 24);
        std::vector<double> sorted(window.end() - static_cast<std::ptrdiff_t>(size), window.end());
        std::sort(sorted.begin(), sorted.end());
        medians.push_back(sorted[size / 2]);
        if (medians.size() >= 100) {
          held = std::max(held, *std::min_element(medians.end() - 100, medians.end()));
        }
      }
      const SSimSpeedHeldRange range = SIMSPEED_HeldRange(compact.games[g], {&curves[0]});
      EXPECT_LE(range.low, held);
      EXPECT_GE(range.high, held);
    }
  }
} // namespace

TEST(
  SimSpeedCompact,
  AnswersAsTheReferenceGamesDo
)
{
  for (unsigned seed = 1; seed <= 6; ++seed) {
    SCOPED_TRACE("file " + std::to_string(seed));
    const std::string text = MadeUpText(seed, 14);
    CompareLobbies(text, SIMSPEED_MakeCompact(text), 100 + seed, {.count = 24, .mostPlayers = 5});
  }
}

TEST(
  SimSpeedCompact,
  AnswersAsTheReferenceGamesDoForSixteenPcs
)
{
  // Many different PCs take turns in being the slowest one, also with collections ten times as long.
  for (unsigned seed = 21; seed <= 24; ++seed) {
    SCOPED_TRACE("file " + std::to_string(seed));
    const std::string text = MadeUpText(seed, 14);
    const SLobbies full{.count = 6, .leastPlayers = 12, .mostPlayers = 16, .gc = seed % 2 == 0 ? 10.0 : 1.0};
    CompareLobbies(text, SIMSPEED_MakeCompact(text), 100 + seed, full);
  }
}

TEST(
  SimSpeedCompact,
  AnswersAsTheShippedGamesDo
)
{
  // From the file as it is shipped, not one made here.
  const std::string bytes = FileBytes("reference.bin");
  SEstimateErrors errors;
  CompareLobbies(ShippedText(), bytes, 7, {.count = 8, .mostPlayers = 3}, &errors);
  CompareLobbies(ShippedText(), bytes, 8, {.count = 1, .leastPlayers = 16, .mostPlayers = 16}, &errors);
  CompareLobbies(ShippedText(), bytes, 9, {.count = 3, .mostPlayers = 3, .gc = 10.0}, &errors);

  // The two estimated figures. Over 8,750 comparisons half of the p99 beats were within 0.6 to 4.6 % by the kind of
  // PC, and the furthest was 24 % off; the game time per real time was at most 0.54 off.
  ASSERT_GT(errors.p99.size(), 20u);
  std::sort(errors.p99.begin(), errors.p99.end());
  std::sort(errors.throughput.begin(), errors.throughput.end());
  EXPECT_LT(errors.p99[errors.p99.size() / 2], 0.06);
  EXPECT_LT(errors.p99.back(), 0.35);
  EXPECT_LT(errors.throughput[errors.throughput.size() / 2], 0.08);
  EXPECT_LT(errors.throughput.back(), 0.7);
}

TEST(
  SimSpeedCompact,
  APcExactlyAtTheLineIsAnsweredByTheRule
)
{
  // Every beat of the game takes 100 ms on this PC, or a hair more or less: +0 holds to within 1e-9 dB.
  std::string text = "scfa-simspeed-reference 1\nreplay 1 2 0 512 1000 10 400\nu 0";
  for (int j = 1; j < 40; ++j) {
    text += ",0";
  }
  text += "\nh 0";
  for (int j = 1; j < 40; ++j) {
    text += ",0";
  }
  text += "\nr ";
  for (int t = 0; t < 400; ++t) {
    text += "Q$";
  }
  text += "\n";
  std::vector<SSimSpeedReference> games;
  ASSERT_TRUE(SIMSPEED_ParseReferences(text, games));
  SSimSpeedCompact compact;
  ASSERT_TRUE(SIMSPEED_ReadCompact(SIMSPEED_MakeCompact(text), compact));
  SimSpeedOriginals originals(text);
  int slow = 0;
  for (const double off : {-1e-6, -1e-9, -1e-10, -1e-12, 0.0, 1e-12, 1e-10, 1e-9, 1e-6, 1e-3}) {
    SProbeCurve curve;
    const double ms = 100.0 * (1.0 + off);
    curve.steps = {{510, ms, ms, ms}, {1510, ms, ms, ms}, {3010, ms, ms, ms}};
    const SSimSpeedGame ask;
    const SSimSpeedGamePrediction full = SIMSPEED_Predict(games, {&curve}, ask);
    ExpectSame(full, SIMSPEED_PredictCompact(compact, originals, {&curve}, ask));
    slow += full.game.share < 1.0 ? 1 : 0;
  }
  EXPECT_GT(slow, 0); // the two sides of the line were both there
  EXPECT_LT(slow, 10);
}

TEST(
  SimSpeedCompact,
  DamagedAndOtherFilesAreRefused
)
{
  const std::string bytes = SIMSPEED_MakeCompact(MadeUpText(3, 4));
  SSimSpeedCompact out;
  ASSERT_TRUE(SIMSPEED_ReadCompact(bytes, out));
  const std::uint32_t source = out.source;
  for (std::size_t size = 0; size < bytes.size(); size += size < 200 ? 1 : 37) {
    ASSERT_FALSE(SIMSPEED_ReadCompact(bytes.substr(0, size), out)) << size;
  }
  EXPECT_FALSE(SIMSPEED_ReadCompact(bytes + '\0', out));
  std::mt19937 random(5);
  for (int i = 0; i < 2000; ++i) {
    std::string changed = bytes;
    changed[random() % changed.size()] ^= static_cast<char>(1u << (random() % 8));
    ASSERT_FALSE(SIMSPEED_ReadCompact(changed, out));
  }
  std::string next = bytes; // the format's next version, whole in itself
  next[8] = static_cast<char>(next[8] + 1);
  EXPECT_FALSE(SIMSPEED_ReadCompact(next, out));
  EXPECT_EQ(out.source, source); // a refused file changes nothing
  EXPECT_TRUE(SIMSPEED_MakeCompact("not a reference file").empty());
  // A game with no 100 beats can't hold a speed for as long; the format has none.
  EXPECT_TRUE(
    SIMSPEED_MakeCompact("scfa-simspeed-reference 1\nreplay 1 2 0 512 1000 10 2\nu 1\nh 1\nr Q$Q$\n").empty()
  );
}

TEST(
  SimSpeedCompact,
  TheReferenceFileAnswersWhenTheCompactOneCannot
)
{
  const std::string text = MadeUpText(11, 14);
  const std::string other = MadeUpText(12, 14);
  const std::string bytes = SIMSPEED_MakeCompact(text);
  std::string damaged = bytes;
  damaged[damaged.size() / 2] ^= 4;
  std::vector<SSimSpeedReference> games;
  ASSERT_TRUE(SIMSPEED_ParseReferences(text, games));
  std::mt19937 random(9);
  const SProbeCurve curve = MadeUpCurve(random, 75.0, 5);
  SSimSpeedGame ask;
  ask.players = 6;
  const SSimSpeedGamePrediction full = SIMSPEED_Predict(games, {&curve}, ask);

  struct SCase
  {
    std::string compact;
    bool used;
  };
  for (const SCase& c :
       {SCase{bytes, true}, SCase{"", false}, SCase{damaged, false}, SCase{SIMSPEED_MakeCompact(other), false}}) {
    SimSpeedReferences references([&text] {
      return text;
    }, [&c] {
      return c.compact;
    });
    EXPECT_EQ(references.Count(true), games.size());
    EXPECT_EQ(references.CompactProblem().empty(), c.used) << references.CompactProblem();
    const SSimSpeedGamePrediction got = references.Predict(true, {&curve}, ask);
    ExpectSame(full, got);
    EXPECT_EQ(full.game.p99Ms == got.game.p99Ms, !c.used); // the original's own figure, not the estimate
    const std::vector<SSimSpeedWeighted> played = references.PlayedRatios(true, ask);
    const std::vector<SSimSpeedWeighted> expected = references.PlayedRatios(false, ask);
    ASSERT_EQ(played.size(), expected.size());
    for (std::size_t i = 0; i < played.size(); ++i) {
      EXPECT_EQ(played[i].value, expected[i].value);
      EXPECT_EQ(played[i].weight, expected[i].weight);
    }
  }

  // The switch off: the compact file isn't even read.
  SimSpeedReferences off([&text] {
    return text;
  }, []() -> std::string {
    throw std::logic_error("read");
  });
  const SSimSpeedGamePrediction got = off.Predict(false, {&curve}, ask);
  ExpectSame(full, got);
  EXPECT_EQ(full.game.p99Ms, got.game.p99Ms);
  EXPECT_EQ(full.game.throughput, got.game.throughput);

  SimSpeedReferences nothing([] {
    return std::string{};
  }, [] {
    return std::string{};
  });
  EXPECT_EQ(nothing.Count(true), 0u);
  EXPECT_EQ(nothing.Count(false), 0u);
}

TEST(
  SimSpeedCompact,
  APredictionThatCannotGoOnFallsBack
)
{
  // A compact file of fourteen games with the source sum of the first ten: it is accepted, and then a prediction asks
  // for the beats of a game the reference file doesn't have.
  const std::string all = MadeUpText(31, 14);
  std::size_t end = 0;
  for (int game = 0; game <= 10; ++game) {
    end = all.find("\nreplay ", end) + 1;
  }
  const std::string text = all.substr(0, end);
  std::vector<SSimSpeedReference> games;
  ASSERT_TRUE(SIMSPEED_ParseReferences(text, games));
  ASSERT_EQ(games.size(), 10u);

  const auto put = [](std::string& bytes, const std::size_t at, const std::uint32_t value) {
    for (std::size_t i = 0; i < 4; ++i) {
      bytes[at + i] = static_cast<char>(value >> (8 * i));
    }
  };
  std::string bytes = SIMSPEED_MakeCompact(all);
  put(bytes, 16, SIMSPEED_SourceSum(text)); // after the magic, the version and the checksum
  std::uint32_t crc = ~0u;
  for (std::size_t i = 16; i < bytes.size(); ++i) {
    crc ^= static_cast<unsigned char>(bytes[i]);
    for (int k = 0; k < 8; ++k) {
      crc = (crc & 1u) != 0u ? 0xEDB88320u ^ (crc >> 1) : crc >> 1;
    }
  }
  put(bytes, 12, ~crc);

  SimSpeedReferences references([&text] {
    return text;
  }, [&bytes] {
    return bytes;
  });
  EXPECT_EQ(references.Count(true), 14u);
  EXPECT_EQ(references.CompactProblem(), "");
  std::mt19937 random(4);
  int fell = 0;
  for (int i = 0; i < 40; ++i) {
    const SProbeCurve curve = MadeUpCurve(random, 50.0 + 5.0 * i, 5);
    SSimSpeedGame ask;
    ask.players = 1 + i % 16;
    ask.mapSize = 256 << (i % 4);
    const bool before = references.CompactProblem().empty();
    const SSimSpeedGamePrediction got = references.Predict(true, {&curve}, ask);
    if (references.CompactProblem().empty()) {
      continue;
    }
    fell += before ? 1 : 0;
    const SSimSpeedGamePrediction full = SIMSPEED_Predict(games, {&curve}, ask);
    ExpectSame(full, got);
    EXPECT_EQ(full.game.p99Ms, got.game.p99Ms); // the reference games' own answer, this time and from then on
  }
  EXPECT_EQ(fell, 1);
  EXPECT_EQ(references.Count(true), 10u);
}

TEST(
  SimSpeedCompact,
  AMissingOriginalGameIsReported
)
{
  // What sends a prediction back to the reference file.
  SimSpeedOriginals originals("scfa-simspeed-reference 1\nreplay 1 2 0 512 1000 10 2\nu 1\nh 1\nr Q$\n");
  EXPECT_THROW((void)originals.Game(0), std::runtime_error); // half its beats
  EXPECT_THROW((void)originals.Game(1), std::runtime_error);
  EXPECT_THROW((void)SimSpeedOriginals("").Game(0), std::runtime_error);
}

TEST(
  SimSpeedCompact,
  LineEndsDoNotChangeTheSource
)
{
  std::string windows;
  for (const char c : std::string("scfa-simspeed-reference 1\n# x\n")) {
    windows += c == '\n' ? "\r\n" : std::string(1, c);
  }
  EXPECT_EQ(SIMSPEED_SourceSum("scfa-simspeed-reference 1\n# x\n"), SIMSPEED_SourceSum(windows));
  EXPECT_NE(
    SIMSPEED_SourceSum("scfa-simspeed-reference 1\n# x\n"), SIMSPEED_SourceSum("scfa-simspeed-reference 1\n# y\n")
  );
}

TEST(
  SimSpeedCompact,
  TheShippedFileIsThatOfTheShippedGames
)
{
  const std::string made = SIMSPEED_MakeCompact(ShippedText());
  ASSERT_FALSE(made.empty());
  if (std::getenv("SCFA_SIMSPEED_WRITE") != nullptr) {
    std::ofstream(std::string(SCFA_SIMSPEED_DATA) + "/reference.bin", std::ios::binary) << made;
  }
  const std::string shipped = FileBytes("reference.bin");
  SSimSpeedCompact ours;
  SSimSpeedCompact file;
  ASSERT_TRUE(SIMSPEED_ReadCompact(made, ours));
  ASSERT_TRUE(SIMSPEED_ReadCompact(shipped, file)) << "run this program with SCFA_SIMSPEED_WRITE=1";
  EXPECT_EQ(file.source, ours.source) << "run this program with SCFA_SIMSPEED_WRITE=1";
  EXPECT_EQ(shipped.size(), made.size());
  // Another C library may round a logarithm the other way, one step of 1/1024 doubling; a range stays a range then.
  ASSERT_EQ(file.games.size(), ours.games.size());
  const auto near = [](const double a, const double b) {
    return a == b || std::abs(a / b - 1.0) < 1.5e-3;
  };
  for (std::size_t g = 0; g < ours.games.size(); ++g) {
    EXPECT_EQ(file.games[g].beats, ours.games[g].beats);
    EXPECT_NEAR(file.games[g].playedRatio, ours.games[g].playedRatio, 1e-9);
    ASSERT_EQ(file.games[g].stretches.size(), ours.games[g].stretches.size());
    for (std::size_t k = 0; k < ours.games[g].stretches.size(); ++k) {
      const SSimSpeedStretch& a = file.games[g].stretches[k];
      const SSimSpeedStretch& b = ours.games[g].stretches[k];
      ASSERT_TRUE(
        near(a.medianLow, b.medianLow) && near(a.medianHigh, b.medianHigh) && near(a.heldLow, b.heldLow) &&
        near(a.heldHigh, b.heldHigh) && near(a.mean, b.mean) && near(a.heapKb, b.heapKb) &&
        a.firstCell == b.firstCell && a.lastCell == b.lastCell
      ) << "game "
        << g << " stretch " << k;
    }
    for (const auto groups : {&SSimSpeedCompactGame::slowest, &SSimSpeedCompactGame::collections}) {
      const std::vector<SSimSpeedBeatGroup>& a = file.games[g].*groups;
      const std::vector<SSimSpeedBeatGroup>& b = ours.games[g].*groups;
      ASSERT_EQ(a.size(), b.size());
      for (std::size_t k = 0; k < a.size(); ++k) {
        ASSERT_TRUE(
          a[k].beats == b[k].beats && near(a[k].ms, b[k].ms) && near(a[k].units, b[k].units) &&
          near(a[k].heapKb, b[k].heapKb)
        ) << "game "
          << g << " group " << k;
      }
    }
  }
}
