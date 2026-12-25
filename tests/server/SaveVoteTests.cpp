// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "moho/sim/SSTIArmyVariableData.h"
#include "moho/sim/SimDriver.h"
#include "remote/SaveVoteMessages.h"
#include "server/ArmyBoard.h"
#include "server/ServerSaveVote.h"

// Issue #577: the save vote of a game on the server. The server runs it among the connected players whose armies are
// still in the game, saves once all agree, and reports the vote's state to every player's game.

namespace
{
  using scfa::remote::ESaveVoteAnswer;
  using scfa::remote::ESaveVotePhase;
  using scfa::server::CServerSaveVote;

  std::vector<CServerSaveVote::SVoter> ThreePlayers()
  {
    return {{11, "Asker"}, {12, "Agrees"}, {13, "AlsoAgrees"}};
  }
} // namespace

TEST(
  ServerSaveVote,
  EveryVoterAgreeingSavesOnce
)
{
  CServerSaveVote vote;
  ASSERT_FALSE(vote.Ask(11, ThreePlayers(), 0.0));
  EXPECT_EQ(vote.State().phase, ESaveVotePhase::Voting);
  EXPECT_EQ(vote.State().voters[0].answer, ESaveVoteAnswer::Yes); // the asker
  EXPECT_FALSE(vote.Tick(1.0));
  vote.Answer(12, true);
  EXPECT_FALSE(vote.Tick(2.0)); // 13 hasn't answered
  vote.Answer(13, true);
  EXPECT_TRUE(vote.Tick(3.0));
  EXPECT_EQ(vote.State().phase, ESaveVotePhase::Saving);
  EXPECT_FALSE(vote.Tick(4.0)); // once
  vote.Saved(true, "Theta_20261213.scfamp");
  EXPECT_EQ(vote.State().phase, ESaveVotePhase::Saved);
  EXPECT_EQ(vote.State().file, "Theta_20261213.scfamp");
}

TEST(
  ServerSaveVote,
  OneNoATimeoutOrALeavingVoterEndsIt
)
{
  {
    CServerSaveVote vote;
    ASSERT_FALSE(vote.Ask(11, ThreePlayers(), 0.0));
    vote.Answer(12, true);
    vote.Answer(13, false);
    EXPECT_FALSE(vote.Tick(1.0));
    EXPECT_EQ(vote.State().phase, ESaveVotePhase::Failed);
    EXPECT_NE(vote.State().text.find("AlsoAgrees said no"), std::string::npos);
  }
  {
    CServerSaveVote vote;
    ASSERT_FALSE(vote.Ask(11, ThreePlayers(), 0.0));
    vote.Answer(12, true);
    EXPECT_FALSE(vote.Tick(CServerSaveVote::kVoteSeconds));
    EXPECT_EQ(vote.State().phase, ESaveVotePhase::Failed);
    EXPECT_NE(vote.State().text.find("in time"), std::string::npos);
  }
  {
    CServerSaveVote vote;
    ASSERT_FALSE(vote.Ask(11, ThreePlayers(), 0.0));
    vote.Left(99); // not a voter: no effect
    EXPECT_EQ(vote.State().phase, ESaveVotePhase::Voting);
    vote.Left(12);
    EXPECT_EQ(vote.State().phase, ESaveVotePhase::Failed);
    vote.Answer(13, true); // too late
    EXPECT_FALSE(vote.Tick(1.0));
  }
}

TEST(
  ServerSaveVote,
  OnlyAVoterAsksAndNotTwiceInAMinute
)
{
  CServerSaveVote vote;
  EXPECT_TRUE(vote.Ask(99, ThreePlayers(), 0.0)); // an observer or a defeated player isn't a voter
  ASSERT_FALSE(vote.Ask(11, ThreePlayers(), 0.0));
  EXPECT_TRUE(vote.Ask(12, ThreePlayers(), 1.0)); // one vote at a time
  vote.Answer(12, false);
  EXPECT_TRUE(vote.Ask(11, ThreePlayers(), 10.0));  // the same asker, too soon
  EXPECT_FALSE(vote.Ask(12, ThreePlayers(), 11.0)); // another asker may
  EXPECT_EQ(vote.State().id, 2u);
  EXPECT_EQ(vote.State().asker, "Agrees");
}

TEST(
  ServerSaveVote,
  ChangesAreReportedOnce
)
{
  CServerSaveVote vote;
  EXPECT_FALSE(vote.TakeChange());
  ASSERT_FALSE(vote.Ask(11, ThreePlayers(), 0.0));
  EXPECT_TRUE(vote.TakeChange());
  EXPECT_FALSE(vote.TakeChange());
  vote.Answer(12, true);
  vote.Answer(12, false); // a second answer is ignored
  const auto change = vote.TakeChange();
  ASSERT_TRUE(change);
  EXPECT_EQ(change->voters[1].answer, ESaveVoteAnswer::Yes);
  EXPECT_EQ(change->phase, ESaveVotePhase::Voting);
}

TEST(
  ServerSaveVote,
  MessagesRoundTrip
)
{
  scfa::remote::SSaveVoteState state;
  state.id = 7;
  state.phase = ESaveVotePhase::Voting;
  state.secondsLeft = 23;
  state.askerUid = 11;
  state.asker = "Asker";
  state.text = "Asker asks to save the game.";
  state.voters = {{11, "Asker", ESaveVoteAnswer::Yes}, {12, "Agrees", ESaveVoteAnswer::Waiting}};
  const std::vector<std::uint8_t> bytes = scfa::remote::EncodeSaveVoteState(state);
  EXPECT_EQ(scfa::remote::SaveVoteKind(bytes), scfa::remote::ESaveVoteKind::State);
  const auto back = scfa::remote::DecodeSaveVoteState(bytes);
  ASSERT_TRUE(back);
  EXPECT_EQ(*back, state);

  std::vector<std::uint8_t> cut = bytes;
  cut.pop_back();
  EXPECT_FALSE(scfa::remote::DecodeSaveVoteState(cut));
  std::vector<std::uint8_t> extra = bytes;
  extra.push_back(0);
  EXPECT_FALSE(scfa::remote::DecodeSaveVoteState(extra));

  EXPECT_EQ(scfa::remote::DecodeSaveVoteAnswer(scfa::remote::EncodeSaveVoteAnswer(true)), true);
  EXPECT_EQ(scfa::remote::DecodeSaveVoteAnswer(scfa::remote::EncodeSaveVoteAnswer(false)), false);
  EXPECT_EQ(scfa::remote::SaveVoteKind(scfa::remote::EncodeSaveVoteAsk()), scfa::remote::ESaveVoteKind::Ask);
  EXPECT_FALSE(scfa::remote::DecodeSaveVoteAnswer(scfa::remote::EncodeSaveVoteAsk()));
  const std::vector<std::uint8_t> badAnswer{24, 2, 7};
  EXPECT_FALSE(scfa::remote::DecodeSaveVoteAnswer(badAnswer));
}

TEST(
  ServerSaveVote,
  ADefeatedArmyIsOut
)
{
  scfa::server::CArmyBoard board;
  moho::SSyncData packet;
  packet.mArmyUpdates.resize(2);
  packet.mArmyUpdates[1].mIsOutOfGame = 1u;
  board.ReadPacket(packet);
  EXPECT_FALSE(board.IsOut(0));
  EXPECT_TRUE(board.IsOut(1));
  EXPECT_FALSE(board.IsOut(5)); // not seen
}
