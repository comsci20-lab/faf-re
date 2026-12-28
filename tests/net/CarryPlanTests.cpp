// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #722): the host's plan for a lobby game with carried players
// (moho/net/CarryPlan.h), the messages that carry it between games, and the match file a simulating PC's game writes
// for its program (moho/net/CarryMatch.h).

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "lua/LuaObject.h"
#include "moho/net/CarryMatch.h"
#include "moho/net/CarryPlan.h"
#include "moho/net/CMessage.h"
#include "moho/net/IMessageReceiver.h"
#include "platform/PlatformDefines.h"

using moho::ECarryReason;
using moho::SCarryLobbyPlayer;
using moho::SCarryOffer;
using moho::SCarryPlan;
using moho::SCarryRules;

namespace
{
  SCarryLobbyPlayer Player(
    const std::int32_t uid,
    const std::uint32_t speed,
    const std::uint16_t port,
    const bool canSimulate = true
  )
  {
    SCarryLobbyPlayer player;
    player.uid = uid;
    player.announced = true;
    player.offer = {.simSpeedPermille = speed, .uploadKbps = 20000, .port = port, .canSimulate = canSimulate};
    player.offer.overLinks = true;
    return player;
  }

  int sTokens = 0;

  std::string CountedToken()
  {
    return "token-" + std::to_string(++sTokens);
  }

  SCarryPlan FourPlayerPlan()
  {
    const std::vector<SCarryLobbyPlayer> players{
      Player(11, 1400, 27351), Player(12, 1200, 27352), Player(13, 600, 27353), Player(14, 500, 27354)
    };
    return moho::MakeCarryPlan(players, SCarryRules{}, 7, &CountedToken);
  }
} // namespace

TEST(
  CarryPlan,
  TheFastPcsSimulateAtTheirPortsAndEveryPlayerGetsAToken
)
{
  const SCarryPlan plan = FourPlayerPlan();
  ASSERT_TRUE(plan.Active());
  EXPECT_EQ(plan.id, 7u);
  ASSERT_EQ(plan.simulating.size(), 2u);
  EXPECT_EQ(plan.simulating[0], (moho::SCarryPlanHost{11, 27351}));
  EXPECT_EQ(plan.simulating[1], (moho::SCarryPlanHost{12, 27352}));
  ASSERT_EQ(plan.carried.size(), 2u);
  EXPECT_TRUE(plan.Simulates(11));
  EXPECT_FALSE(plan.Simulates(13));
  EXPECT_EQ(plan.HostOf(11), 11);
  EXPECT_EQ(plan.HostOf(99), 0);
  EXPECT_EQ(plan.PortOf(12), 27352);
  EXPECT_EQ(plan.PortOf(13), 0);
  EXPECT_EQ(plan.tokens.size(), 4u);
  for (const std::int32_t uid : {11, 12, 13, 14}) {
    EXPECT_FALSE(plan.tokens.at(uid).empty());
  }
  // Each carried player has a host and another simulating PC to go on with.
  for (const moho::SCarryAssignment& entry : plan.carried) {
    EXPECT_TRUE(plan.Simulates(entry.hostUid));
    const std::int32_t second = plan.SecondHostOf(entry.uid);
    EXPECT_TRUE(plan.Simulates(second));
    EXPECT_NE(second, entry.hostUid);
  }
  EXPECT_EQ(plan.SecondHostOf(11), 12);
  EXPECT_EQ(plan.SecondHostOf(12), 11);
}

TEST(
  CarryPlan,
  APlayerOnAnotherExeOrTheHostsSwitchOffMakesAPlainGame
)
{
  std::vector<SCarryLobbyPlayer> players{Player(11, 1400, 27351), Player(12, 1200, 27352), Player(13, 600, 27353)};
  SCarryRules off;
  off.enabled = false;
  const SCarryPlan switchedOff = moho::MakeCarryPlan(players, off, 1, &CountedToken);
  EXPECT_FALSE(switchedOff.Active());
  EXPECT_EQ(switchedOff.reason, ECarryReason::ModeOff);
  EXPECT_TRUE(switchedOff.tokens.empty());

  players[2].announced = false;
  const SCarryPlan other = moho::MakeCarryPlan(players, SCarryRules{}, 2, &CountedToken);
  EXPECT_FALSE(other.Active());
  EXPECT_EQ(other.reason, ECarryReason::PlayerWithoutMode);
}

TEST(
  CarryPlan,
  APcWithoutTheSimulatingProgramIsNeverChosenToSimulate
)
{
  // The fastest PC has no program: it is carried, and the two that have one simulate.
  const std::vector<SCarryLobbyPlayer> players{
    Player(11, 1500, 27351, false), Player(12, 1200, 27352), Player(13, 1100, 27353)
  };
  const SCarryPlan plan = moho::MakeCarryPlan(players, SCarryRules{}, 1, &CountedToken);
  ASSERT_TRUE(plan.Active());
  EXPECT_FALSE(plan.Simulates(11));
  EXPECT_TRUE(plan.Simulates(12));
  EXPECT_TRUE(plan.Simulates(13));

  // With only one PC that has it, nobody can be carried safely: a plain game.
  const std::vector<SCarryLobbyPlayer> one{
    Player(11, 1500, 27351, false), Player(12, 1200, 27352), Player(13, 600, 27353, false)
  };
  const SCarryPlan plain = moho::MakeCarryPlan(one, SCarryRules{}, 2, &CountedToken);
  EXPECT_FALSE(plain.Active());
  EXPECT_EQ(plain.reason, ECarryReason::TooFewCanSimulate);
}

TEST(
  CarryPlan,
  AnOfferComesBackAsItWasSent
)
{
  const SCarryOffer offer{.simSpeedPermille = 850, .uploadKbps = 12000, .port = 27399, .canSimulate = true};
  const std::vector<char> bytes = moho::WriteCarryOffer(offer);
  SCarryOffer read;
  ASSERT_TRUE(moho::ReadCarryOffer(bytes.data(), bytes.size(), read));
  EXPECT_EQ(read, offer);
  EXPECT_FALSE(moho::ReadCarryOffer(bytes.data(), bytes.size() - 1u, read));

  // Each of the three flags travels by itself.
  for (const bool canSimulate : {false, true}) {
    for (const bool relayed : {false, true}) {
      for (const bool overLinks : {false, true}) {
        SCarryOffer flags = offer;
        flags.canSimulate = canSimulate;
        flags.relayed = relayed;
        flags.overLinks = overLinks;
        const std::vector<char> sent = moho::WriteCarryOffer(flags);
        ASSERT_TRUE(moho::ReadCarryOffer(sent.data(), sent.size(), read));
        EXPECT_EQ(read, flags);
      }
    }
  }
}

// Issue #720: a game is among those that simulate for others by its own exe only where that was played.
TEST(
  CarryPlan,
  OwnExeIsOfferedOnlyWhereItWasPlayed
)
{
#if SCFA_PLATFORM_WINDOWS
  EXPECT_EQ(moho::kCarrySimulateOwnExeDefault, sizeof(void*) == 8 ? 1 : 0);
#else
  EXPECT_EQ(moho::kCarrySimulateOwnExeDefault, 0);
#endif
  EXPECT_TRUE(moho::CarryOffersToSimulate(true, true, 1));
  EXPECT_FALSE(moho::CarryOffersToSimulate(true, true, 0));
  // A program named or found beside the game doesn't ask the setting, and without a program there is no offer.
  EXPECT_TRUE(moho::CarryOffersToSimulate(true, false, 0));
  EXPECT_FALSE(moho::CarryOffersToSimulate(false, false, 1));
  EXPECT_FALSE(moho::CarryOffersToSimulate(false, true, 1));
}

TEST(
  CarryPlan,
  ALobbyOnRelayedLinksPlaysAPlainGame
)
{
  // The slow PC would be carried, but its game reaches the others through a relay: no PC knows its address, nor it
  // theirs.
  std::vector<SCarryLobbyPlayer> players{Player(11, 1400, 27351), Player(12, 1200, 27352), Player(13, 600, 27353)};
  ASSERT_TRUE(moho::MakeCarryPlan(players, SCarryRules{}, 1, &CountedToken).Active());
  players[2].offer.relayed = true;
  const SCarryPlan plain = moho::MakeCarryPlan(players, SCarryRules{}, 2, &CountedToken);
  EXPECT_FALSE(plain.Active());
  EXPECT_EQ(plain.reason, ECarryReason::LinksRelayed);
  EXPECT_TRUE(plain.tokens.empty());

  // The reason travels with the plan.
  const std::vector<char> bytes = moho::WriteCarryPlan(plain, 12);
  SCarryPlan read;
  ASSERT_TRUE(moho::ReadCarryPlan(bytes.data(), bytes.size(), read));
  EXPECT_EQ(read.reason, ECarryReason::LinksRelayed);

  // With the mode off, that is the reason the players read.
  SCarryRules off;
  off.enabled = false;
  EXPECT_EQ(moho::MakeCarryPlan(players, off, 3, &CountedToken).reason, ECarryReason::ModeOff);
}

TEST(
  CarryPlan,
  ALobbyOnRelayedLinksPlaysOverItsLinksWhenTheHostAllowsIt
)
{
  std::vector<SCarryLobbyPlayer> players{Player(11, 1400, 27351), Player(12, 1200, 27352), Player(13, 600, 27353)};
  SCarryRules rules;
  rules.tunnel = 1;
  // Direct links: the PCs reach each other at their own addresses.
  EXPECT_FALSE(moho::MakeCarryPlan(players, rules, 1, &CountedToken).tunnel);
  players[2].offer.relayed = true;
  const SCarryPlan plan = moho::MakeCarryPlan(players, rules, 2, &CountedToken);
  ASSERT_TRUE(plan.Active());
  EXPECT_TRUE(plan.tunnel);

  // Every game reads it from the plan.
  const std::vector<char> bytes = moho::WriteCarryPlan(plan, 13);
  SCarryPlan read;
  ASSERT_TRUE(moho::ReadCarryPlan(bytes.data(), bytes.size(), read));
  EXPECT_TRUE(read.tunnel);

  // For tests the host can ask for it in every lobby.
  players[2].offer.relayed = false;
  rules.tunnel = 2;
  EXPECT_TRUE(moho::MakeCarryPlan(players, rules, 3, &CountedToken).tunnel);
}

TEST(
  CarryPlan,
  AGameThatCantPlayOverTheLinksKeepsTheLobbyOffThem
)
{
  // Player 12's game is an older one of ours: it plays the mode, but only by the players' addresses.
  std::vector<SCarryLobbyPlayer> players{Player(11, 1400, 27351), Player(12, 1200, 27352), Player(13, 600, 27353)};
  players[1].offer.overLinks = false;
  SCarryRules rules;
  rules.tunnel = 2;
  const SCarryPlan direct = moho::MakeCarryPlan(players, rules, 1, &CountedToken);
  ASSERT_TRUE(direct.Active());
  EXPECT_FALSE(direct.tunnel);

  // Through a relay it has no address to join: a plain game, as before the links carried the mode.
  rules.tunnel = 1;
  players[2].offer.relayed = true;
  const SCarryPlan plain = moho::MakeCarryPlan(players, rules, 2, &CountedToken);
  EXPECT_FALSE(plain.Active());
  EXPECT_EQ(plain.reason, ECarryReason::LinksRelayed);
}

TEST(
  CarryPlan,
  APlanOfAHostThatKnowsNoFlagsIsRead
)
{
  // Such a host's plan ends after the tokens.
  SCarryPlan plan = FourPlayerPlan();
  plan.tunnel = true;
  const std::vector<char> bytes = moho::WriteCarryPlan(plan, 11);
  SCarryPlan read;
  ASSERT_TRUE(moho::ReadCarryPlan(bytes.data(), bytes.size(), read));
  EXPECT_TRUE(read.tunnel);
  ASSERT_TRUE(moho::ReadCarryPlan(bytes.data(), bytes.size() - 1u, read));
  EXPECT_FALSE(read.tunnel);
  EXPECT_EQ(read.simulating, plan.simulating);
  EXPECT_EQ(read.carried, plan.carried);
  EXPECT_EQ(read.tokens, plan.tokens);
}

TEST(
  CarryPlan,
  ASimulatingPlayerIsToldEveryTokenAndACarriedPlayerOnlyItsOwn
)
{
  const SCarryPlan plan = FourPlayerPlan();
  const std::vector<char> forHost = moho::WriteCarryPlan(plan, 12);
  SCarryPlan atHost;
  ASSERT_TRUE(moho::ReadCarryPlan(forHost.data(), forHost.size(), atHost));
  EXPECT_EQ(atHost, plan);

  const std::vector<char> forCarried = moho::WriteCarryPlan(plan, 13);
  SCarryPlan atCarried;
  ASSERT_TRUE(moho::ReadCarryPlan(forCarried.data(), forCarried.size(), atCarried));
  EXPECT_EQ(atCarried.simulating, plan.simulating);
  EXPECT_EQ(atCarried.carried, plan.carried);
  ASSERT_EQ(atCarried.tokens.size(), 1u);
  EXPECT_EQ(atCarried.tokens.at(13), plan.tokens.at(13));
}

TEST(
  CarryPlan,
  ACutOrImpossiblePlanIsRefused
)
{
  const SCarryPlan plan = FourPlayerPlan();
  const std::vector<char> bytes = moho::WriteCarryPlan(plan, 11);
  SCarryPlan read;
  // The last byte holds the plan's flags, which a plan may lack (APlanOfAHostThatKnowsNoFlagsIsRead).
  for (std::size_t size = 0; size + 1u < bytes.size(); ++size) {
    EXPECT_FALSE(moho::ReadCarryPlan(bytes.data(), size, read)) << "cut to " << size << " bytes";
  }
  // A carried player whose host doesn't simulate.
  SCarryPlan wrongHost = plan;
  wrongHost.carried[0].hostUid = 99;
  const std::vector<char> wrong = moho::WriteCarryPlan(wrongHost, 11);
  EXPECT_FALSE(moho::ReadCarryPlan(wrong.data(), wrong.size(), read));
  // One simulating player alone: the game would end with it.
  SCarryPlan alone = plan;
  alone.simulating.resize(1);
  alone.carried = {{13, 11}, {14, 11}};
  const std::vector<char> single = moho::WriteCarryPlan(alone, 11);
  EXPECT_FALSE(moho::ReadCarryPlan(single.data(), single.size(), read));
}

TEST(
  CarryPlan,
  TheLobbyLineNamesWhoSimulatesAndWhoIsCarried
)
{
  const SCarryPlan plan = FourPlayerPlan();
  const auto name = [](const std::int32_t uid, void*) {
    return "P" + std::to_string(uid);
  };
  const std::string text = moho::CarryPlanText(plan, name, nullptr);
  EXPECT_NE(text.find("Simulating: P11, P12."), std::string::npos) << text;
  EXPECT_NE(text.find("P13 by P"), std::string::npos) << text;
  SCarryPlan plain;
  plain.reason = ECarryReason::EveryoneFastEnough;
  EXPECT_EQ(moho::CarryPlanText(plain, name, nullptr), "Every PC simulates this game: every PC is fast enough.");
}

namespace
{
  LuaPlus::LuaState& State()
  {
    static LuaPlus::LuaState state(LuaPlus::LuaState::LIB_BASE);
    return state;
  }

  LuaPlus::LuaObject NewTable()
  {
    LuaPlus::LuaObject table;
    table.AssignNewTable(&State(), 0, 0);
    return table;
  }
} // namespace

TEST(
  CarryMatch,
  TwoTablesWithTheSameValuesWriteTheSameTextWhateverTheirOrder
)
{
  LuaPlus::LuaObject first = NewTable();
  first.SetString("Victory", "demoralization");
  first.SetString("ScenarioFile", "/maps/scmp_009/scmp_009_scenario.lua");
  first.SetBoolean("AllowObservers", false);
  first.SetNumber("Ratio", 0.1f);
  first.SetInteger("UnitCap", 1000);

  LuaPlus::LuaObject second = NewTable();
  second.SetInteger("UnitCap", 1000);
  second.SetNumber("Ratio", 0.1f);
  second.SetBoolean("AllowObservers", false);
  second.SetString("ScenarioFile", "/maps/scmp_009/scmp_009_scenario.lua");
  second.SetString("Victory", "demoralization");

  const std::string text = moho::LuaSourceText(first);
  EXPECT_EQ(text, moho::LuaSourceText(second));
  EXPECT_EQ(
    text,
    "{['AllowObservers']=false,['Ratio']=0.100000001,['ScenarioFile']='/maps/scmp_009/scmp_009_scenario.lua',"
    "['UnitCap']=1000,['Victory']='demoralization',}"
  );
}

TEST(
  CarryMatch,
  NumberKeysComeFirstAndTextIsEscaped
)
{
  LuaPlus::LuaObject player = NewTable();
  player.SetString("PlayerName", "It's\\me\nhere");
  LuaPlus::LuaObject players = NewTable();
  players.SetObject(2, player);
  players.SetString(1, "first");
  players.SetString("note", "last");
  EXPECT_EQ(moho::LuaSourceText(players), "{[1]='first',[2]={['PlayerName']='It\\'s\\\\me\\nhere',},['note']='last',}");
}

TEST(
  CarryMatch,
  TheMatchFileNamesTheSeedTheCarriedPlayersAndTheTokens
)
{
  LuaPlus::LuaObject options = NewTable();
  options.SetString("ScenarioFile", "/maps/scmp_009/scmp_009_scenario.lua");
  LuaPlus::LuaObject config = NewTable();
  config.SetObject("GameOptions", options);

  SCarryPlan plan;
  plan.simulating = {{11, 27351}, {12, 27352}};
  plan.carried = {{13, 11}, {14, 12}};
  plan.tokens = {{11, "aa"}, {13, "cc"}};
  const std::string text = moho::CarryMatchText(config, 5151, plan);
  EXPECT_NE(text.find("MatchSeed = 5151\n"), std::string::npos) << text;
  EXPECT_NE(
    text.find("MatchConfig = {['GameOptions']={['ScenarioFile']='/maps/scmp_009/scmp_009_scenario.lua',},}\n"),
    std::string::npos
  ) << text;
  EXPECT_NE(text.find("MatchCarried = {[13]=11,[14]=12,}\n"), std::string::npos) << text;
  EXPECT_NE(text.find("MatchTokens = {['11']='aa',['13']='cc',}\n"), std::string::npos) << text;
}

namespace
{
  struct Counted final : moho::IMessageReceiver
  {
    int got = 0;

    void ReceiveMessage(
      moho::CMessage* /*message*/,
      moho::CMessageDispatcher* /*dispatcher*/
    ) override
    {
      ++got;
    }
  };
} // namespace

// The launch of a game with carried players takes the lobby off every link. A link that is connecting again (a
// carried player's game that launched first has closed its own) holds one of the lobby's two ranges: taking the
// other off as well used to stop the game with a broken-invariant report.
TEST(
  CarryPlan,
  ALinkThatIsConnectingAgainAtLaunchGivesUpTheOneRangeItHas
)
{
  constexpr unsigned kFirst = 100;
  constexpr unsigned kSecond = 110;
  moho::CMessageDispatcher link;
  Counted lobby;
  Counted other;
  link.PushReceiver(kFirst, kFirst + 10, &lobby);

  EXPECT_TRUE(link.DropReceiver(kFirst, kFirst + 10, &lobby));
  EXPECT_FALSE(link.DropReceiver(kSecond, kSecond + 10, &lobby)) << "never pushed on a link that is connecting";
  EXPECT_FALSE(link.DropReceiver(kFirst, kFirst + 10, &lobby)) << "already taken off";

  moho::CMessage message(moho::MessageType(static_cast<std::uint8_t>(kFirst)));
  EXPECT_FALSE(link.Dispatch(&message));
  EXPECT_EQ(lobby.got, 0);

  // A range of another receiver, or of other bounds, is left alone.
  link.PushReceiver(kFirst, kFirst + 10, &other);
  EXPECT_FALSE(link.DropReceiver(kFirst, kFirst + 10, &lobby));
  EXPECT_FALSE(link.DropReceiver(kFirst, kFirst + 5, &other));
  EXPECT_TRUE(link.Dispatch(&message));
  EXPECT_EQ(other.got, 1);
  link.RemoveReceiver(kFirst, kFirst + 10, &other);
  EXPECT_FALSE(link.Dispatch(&message));
}
