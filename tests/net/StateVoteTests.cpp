// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #723): the vote of the simulating players on the game's state
// (moho/net/StateVote.h).

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "moho/net/StateVote.h"

using moho::CStateVote;
using moho::EStateVote;
using moho::SStateHash;
using moho::SStateVoteResult;

namespace
{
  SStateHash Hash(
    const std::uint8_t value
  )
  {
    SStateHash hash{};
    hash.fill(value);
    return hash;
  }

  using Results = std::vector<SStateVoteResult>;

  CStateVote VoteOf(
    const std::vector<std::int32_t>& sources
  )
  {
    CStateVote vote;
    vote.SetVoters(sources);
    return vote;
  }
} // namespace

TEST(
  StateVote,
  TwoSimulatingPlayersDoNotVote
)
{
  CStateVote vote = VoteOf({0, 1});
  EXPECT_FALSE(vote.On());
  Results settled;
  vote.Note(50, 0, Hash(1), Hash(1), settled);
  vote.Note(50, 1, Hash(2), Hash(1), settled);
  EXPECT_TRUE(settled.empty());
}

TEST(
  StateVote,
  ABeatIsSettledOnceEverySimulatingPlayerReported
)
{
  CStateVote vote = VoteOf({0, 1, 2});
  ASSERT_TRUE(vote.On());
  Results settled;
  vote.Note(50, 1, Hash(7), Hash(7), settled);
  vote.Note(50, 0, Hash(7), Hash(7), settled);
  EXPECT_TRUE(settled.empty());
  vote.Note(50, 2, Hash(7), Hash(7), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].beat, 50);
  EXPECT_EQ(settled[0].outcome, EStateVote::Agreed);
  EXPECT_EQ(settled[0].reports, 3u);
  EXPECT_EQ(settled[0].majority, 3u);
  EXPECT_TRUE(settled[0].differing.empty());
}

TEST(
  StateVote,
  TheOddPlayerOfThreeIsOutvoted
)
{
  // Seen by a player of the majority: the report that differs comes first and is not judged alone.
  CStateVote vote = VoteOf({0, 1, 2});
  Results settled;
  vote.Note(100, 2, Hash(9), Hash(7), settled);
  vote.Note(100, 0, Hash(7), Hash(7), settled);
  EXPECT_TRUE(settled.empty());
  vote.Note(100, 1, Hash(7), Hash(7), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].outcome, EStateVote::MajorityOurs);
  EXPECT_EQ(settled[0].majority, 2u);
  ASSERT_EQ(settled[0].differing.size(), 1u);
  EXPECT_EQ(settled[0].differing[0].source, 2);
  EXPECT_EQ(settled[0].differing[0].hash, Hash(9));
}

TEST(
  StateVote,
  TheOddPlayerSeesThatItIsOutvoted
)
{
  // Seen by the odd player (source 2): both others report another state than its own.
  CStateVote vote = VoteOf({0, 1, 2});
  Results settled;
  vote.Note(100, 0, Hash(7), Hash(9), settled);
  vote.Note(100, 2, Hash(9), Hash(9), settled);
  vote.Note(100, 1, Hash(7), Hash(9), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].outcome, EStateVote::Outvoted);
  EXPECT_EQ(settled[0].majority, 2u);
  ASSERT_EQ(settled[0].differing.size(), 2u);
  EXPECT_EQ(settled[0].differing[0].source, 0);
  EXPECT_EQ(settled[0].differing[1].source, 1);
}

TEST(
  StateVote,
  NoStateHeldByMostIsADesyncAsBefore
)
{
  CStateVote four = VoteOf({0, 1, 2, 3});
  Results settled;
  four.Note(100, 0, Hash(7), Hash(7), settled);
  four.Note(100, 1, Hash(7), Hash(7), settled);
  four.Note(100, 2, Hash(9), Hash(7), settled);
  four.Note(100, 3, Hash(9), Hash(7), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].outcome, EStateVote::NoMajority);
  EXPECT_EQ(settled[0].differing.size(), 2u);

  // Three players with three states.
  CStateVote three = VoteOf({0, 1, 2});
  settled.clear();
  three.Note(100, 0, Hash(1), Hash(1), settled);
  three.Note(100, 1, Hash(2), Hash(1), settled);
  three.Note(100, 2, Hash(3), Hash(1), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].outcome, EStateVote::NoMajority);
}

TEST(
  StateVote,
  APlayerThatLeftIsNotWaitedFor
)
{
  CStateVote vote = VoteOf({0, 1, 2});
  Results settled;
  // Source 2 reported beat 100 with another state, then left before reporting beat 150.
  vote.Note(100, 2, Hash(9), Hash(7), settled);
  vote.Note(100, 0, Hash(7), Hash(7), settled);
  vote.Note(150, 0, Hash(8), Hash(8), settled);
  vote.Note(150, 1, Hash(8), Hash(8), settled);
  EXPECT_TRUE(settled.empty());
  vote.VoterLeft(2, settled);
  // Beat 150 has everyone still in the game; beat 100 still waits for source 1.
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].beat, 150);
  EXPECT_EQ(settled[0].outcome, EStateVote::Agreed);
  settled.clear();
  // Its report of beat 100 still counts: two of the three reports are this player's state.
  vote.Note(100, 1, Hash(7), Hash(7), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].beat, 100);
  EXPECT_EQ(settled[0].outcome, EStateVote::MajorityOurs);
  EXPECT_EQ(settled[0].reports, 3u);

  // With two players left, a difference has no majority.
  settled.clear();
  vote.Note(200, 0, Hash(5), Hash(5), settled);
  vote.Note(200, 1, Hash(6), Hash(5), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].outcome, EStateVote::NoMajority);
}

TEST(
  StateVote,
  ABeatThatStaysOpenIsSettledWithWhatItHas
)
{
  CStateVote vote = VoteOf({0, 1, 2});
  Results settled;
  vote.Note(100, 0, Hash(7), Hash(7), settled);
  vote.Note(100, 2, Hash(9), Hash(7), settled);
  // Source 1 never reports beat 100; the game goes on.
  for (std::int32_t beat = 150; beat <= 100 + CStateVote::kSettleAfterBeats; beat += 50) {
    vote.Note(beat, 0, Hash(1), Hash(1), settled);
    vote.Note(beat, 1, Hash(1), Hash(1), settled);
    vote.Note(beat, 2, Hash(1), Hash(1), settled);
  }
  for (const SStateVoteResult& result : settled) {
    EXPECT_NE(result.beat, 100);
  }
  settled.clear();
  vote.Note(100 + CStateVote::kSettleAfterBeats + 1, 0, Hash(1), Hash(1), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].beat, 100);
  EXPECT_EQ(settled[0].reports, 2u);
  EXPECT_EQ(settled[0].outcome, EStateVote::NoMajority); // one against one: nobody is outvoted
}

TEST(
  StateVote,
  APlayersSecondReportOfABeatDoesNotCount
)
{
  CStateVote vote = VoteOf({0, 1, 2});
  Results settled;
  vote.Note(100, 2, Hash(9), Hash(7), settled);
  vote.Note(100, 2, Hash(9), Hash(7), settled);
  vote.Note(100, 0, Hash(7), Hash(7), settled);
  EXPECT_TRUE(settled.empty());
  vote.Note(100, 1, Hash(7), Hash(7), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].reports, 3u);
  EXPECT_EQ(settled[0].outcome, EStateVote::MajorityOurs);
}

TEST(
  StateVote,
  AReportUnderASourceWithoutAVoteDoesNotCount
)
{
  // Sources 5 and 6 are carried players': any simulating player may speak for them, so they must not vote.
  CStateVote vote = VoteOf({0, 1, 2});
  EXPECT_TRUE(vote.IsVoter(2));
  EXPECT_FALSE(vote.IsVoter(5));
  Results settled;
  vote.Note(100, 5, Hash(9), Hash(7), settled);
  vote.Note(100, 6, Hash(9), Hash(7), settled);
  vote.Note(100, 0, Hash(7), Hash(7), settled);
  vote.Note(100, 1, Hash(7), Hash(7), settled);
  EXPECT_TRUE(settled.empty());
  vote.Note(100, 2, Hash(9), Hash(7), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].outcome, EStateVote::MajorityOurs);
  EXPECT_EQ(settled[0].reports, 3u);
  EXPECT_EQ(settled[0].majority, 2u);
  ASSERT_EQ(settled[0].differing.size(), 1u);
  EXPECT_EQ(settled[0].differing[0].source, 2);
}

TEST(
  StateVote,
  APlayerThatLeftHasNoVoteOnLaterReports
)
{
  CStateVote vote = VoteOf({0, 1, 2, 3});
  Results settled;
  vote.VoterLeft(3, settled);
  EXPECT_FALSE(vote.IsVoter(3));
  // What it still sends doesn't count, and the three that are left settle a beat by themselves.
  vote.Note(150, 3, Hash(9), Hash(7), settled);
  vote.Note(150, 0, Hash(7), Hash(7), settled);
  vote.Note(150, 1, Hash(7), Hash(7), settled);
  EXPECT_TRUE(settled.empty());
  vote.Note(150, 2, Hash(7), Hash(7), settled);
  ASSERT_EQ(settled.size(), 1u);
  EXPECT_EQ(settled[0].outcome, EStateVote::Agreed);
  EXPECT_EQ(settled[0].reports, 3u);
}
