// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #722): who simulates and who carries whom at launch
// (moho/net/CarryChoice.h). A game is plain P2P unless every player has the mode and somebody is too slow; then the
// fast PCs simulate, at least two, and the others are spread over them by upload.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "moho/net/CarryChoice.h"

using moho::ChooseCarryPlan;
using moho::ECarryReason;
using moho::SCarryAssignment;
using moho::SCarryChoice;
using moho::SCarryPlayer;
using moho::SCarryRules;

namespace
{
  SCarryPlayer Player(
    const std::int32_t uid,
    const std::uint32_t speed,
    const std::uint32_t uploadKbps = 20000
  )
  {
    return {.uid = uid, .hasMode = true, .simSpeedPermille = speed, .uploadKbps = uploadKbps};
  }

  using Uids = std::vector<std::int32_t>;
  using Carried = std::vector<SCarryAssignment>;
} // namespace

TEST(
  CarryChoice,
  EveryPcFastEnoughIsPlainP2P
)
{
  const std::vector players{Player(1, 1800), Player(2, 1000), Player(3, 1200), Player(4, 0)};
  const SCarryChoice choice = ChooseCarryPlan(players, {});
  EXPECT_TRUE(choice.Plain());
  EXPECT_TRUE(choice.simulating.empty());
  EXPECT_EQ(choice.reason, ECarryReason::EveryoneFastEnough);
}

TEST(
  CarryChoice,
  OneSlowPcIsCarriedByTheHostWithTheMostUpload
)
{
  const std::vector players{Player(1, 1500, 8000), Player(2, 600), Player(3, 2000, 4000), Player(4, 1100, 30000)};
  const SCarryChoice choice = ChooseCarryPlan(players, {});
  EXPECT_EQ(choice.reason, ECarryReason::Split);
  EXPECT_EQ(choice.simulating, (Uids{3, 1, 4})); // fastest first
  EXPECT_EQ(choice.carried, (Carried{{2, 4}}));
}

TEST(
  CarryChoice,
  SeveralSlowPcsAreSpreadOverTheHostsByUpload
)
{
  // Room at 1,700 kbit/s a carried player and half the upload: host 1 has 3 places, host 2 has 2, host 3 has 1.
  const std::vector players{
    Player(1, 2000, 10200),
    Player(2, 1900, 6800),
    Player(3, 1800, 3400),
    Player(11, 400),
    Player(12, 900),
    Player(13, 700),
    Player(14, 999),
    Player(15, 300),
  };
  SCarryRules rules;
  rules.uploadSharePercent = 50;
  const SCarryChoice choice = ChooseCarryPlan(players, rules);
  EXPECT_EQ(choice.reason, ECarryReason::Split);
  EXPECT_EQ(choice.simulating, (Uids{1, 2, 3}));
  // 11 to host 1 (3 left), 12 to host 1 or 2 (2 each: the one carrying fewer, host 2), 13 to host 1 (2 left),
  // 14 to a host with 1 left that carries fewest (host 3), 15 to host 1 or 2 (1 each, 2 and 1 carried: host 2).
  EXPECT_EQ(choice.carried, (Carried{{11, 1}, {12, 2}, {13, 1}, {14, 3}, {15, 2}}));
}

TEST(
  CarryChoice,
  TooLittleUploadIsPlainP2P
)
{
  // Two fast PCs with room for one carried player each, three slow PCs.
  const std::vector players{
    Player(1, 2000, 3400), Player(2, 1500, 3400), Player(3, 500), Player(4, 500), Player(5, 500)
  };
  const SCarryChoice choice = ChooseCarryPlan(players, {});
  EXPECT_TRUE(choice.Plain());
  EXPECT_TRUE(choice.simulating.empty());
  EXPECT_EQ(choice.reason, ECarryReason::TooLittleUpload);

  // A host that announced no upload carries nobody, unless the lobby says what to take for it.
  const std::vector unmeasured{Player(1, 2000, 0), Player(2, 1500, 0), Player(3, 500)};
  EXPECT_EQ(ChooseCarryPlan(unmeasured, {}).reason, ECarryReason::TooLittleUpload);
  SCarryRules rules;
  rules.unmeasuredUploadKbps = 3400;
  EXPECT_EQ(ChooseCarryPlan(unmeasured, rules).carried, (Carried{{3, 1}}));
}

TEST(
  CarryChoice,
  APlayerWithoutTheModeMakesItPlainP2P
)
{
  std::vector players{Player(1, 2000), Player(2, 1500), Player(3, 300)};
  players[1].hasMode = false;
  const SCarryChoice choice = ChooseCarryPlan(players, {});
  EXPECT_TRUE(choice.Plain());
  EXPECT_EQ(choice.reason, ECarryReason::PlayerWithoutMode);
}

TEST(
  CarryChoice,
  TheHostCanTurnItOffAndTwoPlayersNeverSplit
)
{
  const std::vector players{Player(1, 2000), Player(2, 1500), Player(3, 300)};
  SCarryRules off;
  off.enabled = false;
  EXPECT_EQ(ChooseCarryPlan(players, off).reason, ECarryReason::ModeOff);
  EXPECT_TRUE(ChooseCarryPlan(players, off).Plain());

  const std::vector two{Player(1, 2000), Player(2, 300)};
  EXPECT_EQ(ChooseCarryPlan(two, {}).reason, ECarryReason::TooFewPlayers);
  EXPECT_TRUE(ChooseCarryPlan(two, {}).Plain());
}

TEST(
  CarryChoice,
  AtLeastTwoSimulateEvenWhenOnlyOneIsFast
)
{
  const std::vector players{Player(1, 2000), Player(2, 800), Player(3, 600), Player(4, 900)};
  const SCarryChoice choice = ChooseCarryPlan(players, {});
  EXPECT_EQ(choice.reason, ECarryReason::Split);
  EXPECT_EQ(choice.simulating, (Uids{1, 4})); // the fastest of the slow ones simulates too
  EXPECT_EQ(choice.carried, (Carried{{2, 1}, {3, 4}}));
}

TEST(
  CarryChoice,
  EveryPlayersGameGetsTheSameChoiceWhateverOrderItHoldsThePlayersIn
)
{
  std::vector players{
    Player(7, 1500, 9000), Player(3, 1500, 9000), Player(9, 400), Player(5, 400), Player(1, 2500, 5000), Player(8, 0)
  };
  std::ranges::sort(players, {}, &SCarryPlayer::uid);
  const SCarryChoice first = ChooseCarryPlan(players, {});
  ASSERT_EQ(first.reason, ECarryReason::Split);
  EXPECT_EQ(first.simulating, (Uids{1, 3, 7, 8})); // equal speeds by uid; the unmeasured one counts as just fast enough
  do {
    const SCarryChoice other = ChooseCarryPlan(players, {});
    ASSERT_EQ(other.simulating, first.simulating);
    ASSERT_EQ(other.carried, first.carried);
  } while (std::ranges::next_permutation(players, {}, &SCarryPlayer::uid).found);
}

TEST(
  CarryChoice,
  ATenMbitUploadCarriesFourPlayers
)
{
  // Two fast PCs with 10 Mbit/s up each and eight slow ones: four each, and no room for a ninth.
  std::vector players{Player(1, 1500, 10000), Player(2, 1400, 10000)};
  for (std::int32_t uid = 3; uid <= 10; ++uid) {
    players.push_back(Player(uid, 500, 3000));
  }
  const SCarryChoice eight = ChooseCarryPlan(players, {});
  ASSERT_EQ(eight.reason, ECarryReason::Split);
  EXPECT_EQ(eight.simulating, (Uids{1, 2}));
  ASSERT_EQ(eight.carried.size(), 8u);
  EXPECT_EQ(
    std::ranges::count_if(
      eight.carried,
      [](const SCarryAssignment& entry) {
    return entry.hostUid == 1;
  }
    ),
    4
  );
  EXPECT_EQ(
    std::ranges::count_if(
      eight.carried,
      [](const SCarryAssignment& entry) {
    return entry.hostUid == 2;
  }
    ),
    4
  );
  // When either host leaves, the other one has room for four of the eight only.
  EXPECT_FALSE(eight.holdsAfterHostLoss);

  players.push_back(Player(11, 500, 3000));
  const SCarryChoice nine = ChooseCarryPlan(players, {});
  EXPECT_TRUE(nine.Plain());
  EXPECT_EQ(nine.reason, ECarryReason::TooLittleUpload);
}

TEST(
  CarryChoice,
  ThePlanSaysWhetherItHoldsWhenAHostLeaves
)
{
  // Two hosts with room for four each and four carried players: either host alone can carry them all.
  std::vector players{Player(1, 1500, 10000), Player(2, 1400, 10000)};
  for (std::int32_t uid = 3; uid <= 6; ++uid) {
    players.push_back(Player(uid, 500, 3000));
  }
  const SCarryChoice four = ChooseCarryPlan(players, {});
  ASSERT_EQ(four.reason, ECarryReason::Split);
  EXPECT_TRUE(four.holdsAfterHostLoss);

  // A fifth one fits on the two hosts together, and no longer on one.
  players.push_back(Player(7, 500, 3000));
  const SCarryChoice five = ChooseCarryPlan(players, {});
  ASSERT_EQ(five.reason, ECarryReason::Split);
  EXPECT_EQ(five.carried.size(), 5u);
  EXPECT_FALSE(five.holdsAfterHostLoss);

  // A plain game has nothing to hold.
  EXPECT_FALSE(ChooseCarryPlan(std::vector{Player(1, 1500), Player(2, 1400)}, {}).holdsAfterHostLoss);
}
