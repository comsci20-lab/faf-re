// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Added in our engine implementation, server mode (docs/CLIENT_SERVER.md "Own units on the client"): the server-mode
// client's prediction of its own units (src/remote/client/OwnUnitPredictor.h) against a scripted server: an order
// given at a click moves the unit at once, the server's data then takes over without a jump, a wrong guess fades out,
// a refused order puts the unit back, and units that must not lead are left alone.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "remote/client/OwnUnitPredictor.h"

namespace
{
  using scfa::remote::client::COwnUnitPredictor;
  using scfa::remote::client::SPredictConfig;
  using scfa::remote::client::SPredictMotion;
  using scfa::remote::client::SSynthTransform;

  constexpr std::uint32_t kTank = 0x00100001u;
  constexpr float kSpeed = 3.0f; // per second

  [[nodiscard]] SPredictMotion Tank()
  {
    SPredictMotion motion;
    motion.maxSpeed = kSpeed;
    motion.acceleration = 30.0f; // reaches full speed within a beat
    motion.brake = 30.0f;
    motion.turnRateDegrees = 0.0f; // turns at once
    motion.groundFollow = false;
    motion.leads = true;
    return motion;
  }

  [[nodiscard]] SSynthTransform At(
    const float x,
    const float z
  )
  {
    SSynthTransform t;
    t.px = x;
    t.pz = z;
    return t;
  }

  [[nodiscard]] float Gap(
    const SSynthTransform& a,
    const SSynthTransform& b
  )
  {
    return std::hypot(a.px - b.px, a.pz - b.pz);
  }

  [[nodiscard]] float YawOf(
    const SSynthTransform& t
  )
  {
    const float fx = 2.0f * (t.qx * t.qz + t.qw * t.qy);
    const float fz = 1.0f - 2.0f * (t.qx * t.qx + t.qy * t.qy);
    return std::atan2(fx, fz);
  }

  /**
   * A scripted game: the server holds the unit's place per beat (`place`), views reach the client `latency` beats
   * after their beat, the display stands `depth` beats behind the newest view, and the lead is `lead` beats, plus the
   * predictor's measured reaction with `leadsReaction` (as the driver adds it).
   */
  struct SRig
  {
    COwnUnitPredictor predictor;
    std::function<SSynthTransform(std::int32_t)> place;
    std::int32_t latency = 2;
    std::int32_t depth = 2;
    std::int32_t lead = 6;
    bool leadsReaction = false;
    std::int32_t fed = -1; // the newest beat fed
    SPredictMotion motion = Tank();
    std::vector<SSynthTransform> shown; // every tick's `cur`

    /** The client at wall beat `now`: views up to `now - latency` came; the display ticks once. */
    void Tick(
      const std::int32_t now
    )
    {
      const std::int32_t newest = now - latency;
      while (fed < newest) {
        ++fed;
        predictor.OnServerTransform(fed, kTank, place(fed), motion);
        predictor.EndServerBeat(fed);
      }
      predictor.BeginDisplay(newest - depth, lead + (leadsReaction ? predictor.ReactionBeats() : 0), true);
      SSynthTransform last;
      SSynthTransform cur;
      ASSERT_TRUE(predictor.Display(kTank, last, cur));
      if (!shown.empty()) {
        EXPECT_FLOAT_EQ(last.px, shown.back().px);
        EXPECT_FLOAT_EQ(last.pz, shown.back().pz);
      }
      shown.push_back(cur);
    }
  };

  /** The server moves the unit from (0, 0) along +x at full speed from beat `start` on. */
  [[nodiscard]] std::function<SSynthTransform(std::int32_t)> MovesFrom(
    const std::int32_t start,
    const float speedPerSecond = kSpeed
  )
  {
    return [=](const std::int32_t beat) {
      const float x = beat <= start ? 0.0f : speedPerSecond * 0.1f * static_cast<float>(beat - start);
      SSynthTransform t = At(x, 0.0f);
      const float yaw = 3.14159265f * 0.5f; // facing +x
      t.qw = std::cos(yaw * 0.5f);
      t.qy = std::sin(yaw * 0.5f);
      return beat <= start ? At(0.0f, 0.0f) : t;
    };
  }
} // namespace

TEST(
  OwnUnitPredictor,
  ShowsTheServersDataUpToTheNewestView
)
{
  SRig rig;
  rig.place = MovesFrom(0);
  rig.lead = 0;
  for (std::int32_t now = 3; now < 30; ++now) {
    rig.Tick(now);
    const std::int32_t displayBeat = now - rig.latency - rig.depth;
    EXPECT_NEAR(rig.shown.back().px, rig.place(displayBeat).px, 1e-4f) << "beat " << displayBeat;
  }
  EXPECT_EQ(rig.predictor.Stats().predictedDisplayed, 0u);
}

// A commander (no MaxBrake in its blueprint) walking at full speed and sent the other way slows down at its
// acceleration, as the engine's steering brakes it, and doesn't stop dead on the click's tick.
TEST(
  OwnUnitPredictor,
  AUnitWithoutMaxBrakeSlowsAtItsAccelerationWhenSentBack
)
{
  constexpr float kCommanderSpeed = 1.7f;
  SRig rig;
  rig.motion.maxSpeed = kCommanderSpeed;
  rig.motion.acceleration = 1.7f;
  rig.motion.brake = 0.0f;
  rig.motion.turnRateDegrees = 90.0f;
  rig.place = MovesFrom(0, kCommanderSpeed); // the server keeps it going: only the prediction turns it
  constexpr std::int32_t kClick = 40;
  for (std::int32_t now = 3; now < kClick; ++now) {
    rig.Tick(now);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.x = -100.0f; // behind it
  command.expectedBeat = kClick + 2;
  rig.predictor.OnCommandSent(command);
  for (std::int32_t now = kClick; now < kClick + 4; ++now) {
    rig.Tick(now);
  }
  const float fullStep = kCommanderSpeed * 0.1f;
  // Braking at 1.7 per second squared takes 0.017 off a beat's step each beat.
  for (std::size_t i = rig.shown.size() - 4; i < rig.shown.size(); ++i) {
    const float step = Gap(rig.shown[i - 1], rig.shown[i]);
    EXPECT_GT(step, fullStep * 0.6f) << "tick " << i;
  }
}

TEST(
  OwnUnitPredictor,
  AClickMovesTheUnitAtOnceAndTheServerTakesOverWithoutAJump
)
{
  // The click at wall beat 20; the command reaches the server 2 beats later and goes in there (beat 22); its view
  // reaches the client at 24. The display shows beat now - 4 and leads 6: the server's beat 22 shows at wall beat 20.
  constexpr std::int32_t kClick = 20;
  constexpr std::int32_t kApplied = 22;
  SRig rig;
  rig.leadsReaction = true;
  rig.place = MovesFrom(kApplied);
  for (std::int32_t now = 3; now < kClick; ++now) {
    rig.Tick(now);
  }
  const float before = rig.shown.back().px;
  EXPECT_NEAR(before, 0.0f, 1e-5f);
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.x = 100.0f;
  command.expectedBeat = kApplied;
  rig.predictor.OnCommandSent(command);

  float largestStep = 0.0f;
  for (std::int32_t now = kClick; now < kClick + 40; ++now) {
    if (now == kClick + 2) {
      rig.predictor.OnCommandAnswered(kApplied); // the answer comes a round trip after the click
    }
    rig.Tick(now);
    largestStep = std::max(largestStep, Gap(rig.shown[rig.shown.size() - 2], rig.shown.back()));
  }
  // It moved on the click's own tick.
  const std::size_t clickTick = static_cast<std::size_t>(kClick - 3);
  EXPECT_GT(rig.shown[clickTick].px, 0.05f);
  // Never faster than a beat at full speed plus a little of a fading correction.
  EXPECT_LE(largestStep, kSpeed * 0.1f * 1.5f);
  // In the end it stands where the server has it at the led beat.
  const std::int32_t lastNow = kClick + 39;
  const float expected = rig.place(lastNow - rig.latency - rig.depth + rig.lead + rig.predictor.ReactionBeats()).px;
  EXPECT_NEAR(rig.shown.back().px, expected, 0.05f);
  // The server's first step came a beat after the order's: the predictor measured that.
  EXPECT_EQ(rig.predictor.ReactionBeats(), 1);
  EXPECT_EQ(rig.predictor.Stats().answerOrderLost, 0u);
}

TEST(
  OwnUnitPredictor,
  AWrongGuessFadesInsteadOfJumping
)
{
  // The server applies the order 3 beats later than the client expected and moves at half the speed the blueprint
  // says (a slope, a crowd): the prediction is wrong for a while and must ease onto the server's track.
  constexpr std::int32_t kClick = 20;
  SRig rig;
  rig.place = MovesFrom(25, kSpeed * 0.5f);
  for (std::int32_t now = 3; now < kClick; ++now) {
    rig.Tick(now);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.x = 100.0f;
  command.expectedBeat = 22;
  rig.predictor.OnCommandSent(command);
  float largestStep = 0.0f;
  for (std::int32_t now = kClick; now < kClick + 60; ++now) {
    if (now == kClick + 5) {
      rig.predictor.OnCommandAnswered(25);
    }
    rig.Tick(now);
    largestStep = std::max(largestStep, Gap(rig.shown[rig.shown.size() - 2], rig.shown.back()));
  }
  EXPECT_LE(largestStep, kSpeed * 0.1f * 2.0f) << "a correction jumped";
  const std::int32_t lastNow = kClick + 59;
  EXPECT_NEAR(rig.shown.back().px, rig.place(lastNow - rig.latency - rig.depth + rig.lead).px, 0.1f);
  EXPECT_GT(rig.predictor.Stats().corrections, 0u);
  EXPECT_EQ(rig.predictor.Stats().snaps, 0u);
}

TEST(
  OwnUnitPredictor,
  ARefusedOrderPutsTheUnitBack
)
{
  SRig rig;
  rig.leadsReaction = true;
  rig.place = [](std::int32_t) {
    return At(0.0f, 0.0f);
  };
  for (std::int32_t now = 3; now < 20; ++now) {
    rig.Tick(now);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.x = 100.0f;
  command.expectedBeat = 22;
  rig.predictor.OnCommandSent(command);
  rig.Tick(20);
  rig.Tick(21);
  EXPECT_GT(rig.shown.back().px, 0.1f);
  rig.predictor.OnCommandAnswered(std::nullopt);
  for (std::int32_t now = 22; now < 40; ++now) {
    rig.Tick(now);
  }
  EXPECT_NEAR(rig.shown.back().px, 0.0f, 0.02f);
  EXPECT_EQ(rig.predictor.Stats().refused, 1u);
}

TEST(
  OwnUnitPredictor,
  ALeadChangeDoesNotJump
)
{
  SRig rig;
  rig.place = MovesFrom(0);
  rig.lead = 2;
  for (std::int32_t now = 3; now < 20; ++now) {
    rig.Tick(now);
  }
  rig.lead = 8; // six beats more: 1.8 units at once without smoothing
  for (std::int32_t now = 20; now < 40; ++now) {
    rig.Tick(now);
    EXPECT_LE(Gap(rig.shown[rig.shown.size() - 2], rig.shown.back()), 0.3f + 1.8f * 0.5f) << "tick " << now;
  }
  const std::int32_t lastNow = 39;
  EXPECT_NEAR(rig.shown.back().px, rig.place(lastNow - rig.latency - rig.depth + rig.lead).px, 0.1f);
}

TEST(
  OwnUnitPredictor,
  ATeleportSnaps
)
{
  SRig rig;
  rig.place = [](const std::int32_t beat) {
    return beat < 15 ? At(0.0f, 0.0f) : At(0.0f, 200.0f);
  };
  rig.lead = 0;
  for (std::int32_t now = 3; now < 30; ++now) {
    rig.Tick(now);
  }
  EXPECT_NEAR(rig.shown.back().pz, 200.0f, 1e-3f);
}

TEST(
  OwnUnitPredictor,
  ACatchUpTickHoldsTheUnit
)
{
  SRig rig;
  rig.place = MovesFrom(0);
  for (std::int32_t now = 3; now < 10; ++now) {
    rig.Tick(now);
  }
  rig.predictor.BeginDisplay(4, rig.lead, false);
  SSynthTransform last;
  SSynthTransform cur;
  ASSERT_TRUE(rig.predictor.Display(kTank, last, cur));
  EXPECT_FLOAT_EQ(last.px, rig.shown.back().px);
  EXPECT_FLOAT_EQ(cur.px, rig.shown.back().px);
}

TEST(
  OwnUnitPredictor,
  UnitsThatMustNotLeadAreLeftAlone
)
{
  COwnUnitPredictor predictor;
  SPredictMotion air = Tank();
  air.leads = false;
  predictor.OnServerTransform(1, kTank, At(1.0f, 1.0f), air);
  predictor.EndServerBeat(1);
  predictor.BeginDisplay(1, 5, true);
  SSynthTransform last;
  SSynthTransform cur;
  EXPECT_FALSE(predictor.Display(kTank, last, cur));
  EXPECT_FALSE(predictor.Display(0x00100099u, last, cur)); // not known at all
  EXPECT_FALSE(predictor.LeadAt(kTank, 6, cur));
}

namespace
{
  /** How far the effects' place for each view's beat lands from the unit drawn when that beat is shown. */
  struct SEffectGaps
  {
    float leadMean = 0.0f; // asking `LeadAt` when the view arrives, as the effects do
    float leadMost = 0.0f;
    float dataMean = 0.0f; // the view's own place, as the effects read it before
    float dataMost = 0.0f;
  };

  /**
   * The client from wall beat 3 to `end`: when a view arrives its effects ask `LeadAt` for the beat it will be shown
   * at (its beat plus the lead shown), as `CNetworkSimDriver::EffectLead` does; `depth` ticks later the display draws
   * that beat. Gaps are taken from `from` on.
   */
  [[nodiscard]] SEffectGaps EffectGaps(
    SRig& rig,
    const std::int32_t from,
    const std::int32_t end
  )
  {
    std::vector<std::pair<std::int32_t, SSynthTransform>> asked; // view beat, where its effects went
    SEffectGaps gaps;
    std::int32_t measured = 0;
    for (std::int32_t now = 3; now < end; ++now) {
      const std::int32_t newest = now - rig.latency;
      while (rig.fed < newest) {
        ++rig.fed;
        rig.predictor.OnServerTransform(rig.fed, kTank, rig.place(rig.fed), rig.motion);
        rig.predictor.EndServerBeat(rig.fed);
        SSynthTransform ahead;
        if (rig.predictor.LeadAt(kTank, rig.fed + rig.predictor.ShownLead(), ahead)) {
          asked.emplace_back(rig.fed, ahead);
        }
      }
      rig.Tick(now);
      const std::int32_t shownBeat = newest - rig.depth;
      for (const auto& [beat, at] : asked) {
        if (beat != shownBeat || now < from) {
          continue;
        }
        const float lead = Gap(at, rig.shown.back());
        const float data = Gap(rig.place(beat), rig.shown.back());
        gaps.leadMean += lead;
        gaps.dataMean += data;
        gaps.leadMost = std::max(gaps.leadMost, lead);
        gaps.dataMost = std::max(gaps.dataMost, data);
        ++measured;
      }
    }
    if (measured > 0) {
      gaps.leadMean /= static_cast<float>(measured);
      gaps.dataMean /= static_cast<float>(measured);
    }
    return gaps;
  }

  /** The server moves the unit along +x from beat 0 and turns it to +z at beat `turn` (a re-order the data shows). */
  [[nodiscard]] std::function<SSynthTransform(std::int32_t)> MovesThenTurns(
    const std::int32_t turn
  )
  {
    return [=](const std::int32_t beat) {
      const float step = kSpeed * 0.1f;
      const float x = step * static_cast<float>(std::min(std::max(beat, 0), turn));
      const float z = step * static_cast<float>(std::max(0, beat - turn));
      SSynthTransform t = At(x, z);
      const float yaw = beat > turn ? 0.0f : 3.14159265f * 0.5f;
      t.qw = std::cos(yaw * 0.5f);
      t.qy = std::sin(yaw * 0.5f);
      return t;
    };
  }
} // namespace

// The effects that follow an own unit ask, when a view arrives, where the screen will draw the unit when that view's
// beat is shown: on a steady move that is the place drawn then, where the view's own place stands the lead behind.
TEST(
  OwnUnitPredictor,
  WhereAViewsBeatWillBeDrawnIsWhereTheDisplayDrawsIt
)
{
  SRig rig;
  rig.place = MovesFrom(0);
  SSynthTransform ahead;
  EXPECT_FALSE(rig.predictor.LeadAt(kTank, 5, ahead)); // nothing drawn yet
  const SEffectGaps gaps = EffectGaps(rig, 20, 40);
  EXPECT_EQ(rig.predictor.ShownLead(), rig.lead);
  EXPECT_LT(gaps.leadMost, 1e-3f);
  // The view's place stands the lead's distance behind: before, the effects trailed the unit by that much.
  EXPECT_NEAR(gaps.dataMean, kSpeed * 0.1f * static_cast<float>(rig.lead), 1e-3f);
  EXPECT_FALSE(rig.predictor.LeadAt(0x00100099u, 25, ahead)); // not known at all
}

// When the unit turns, the place asked for when a view arrived misses what is drawn later by the correction the
// newer views bring, far less than the view's own place misses it.
TEST(
  OwnUnitPredictor,
  AViewsEffectsStayCloseToTheUnitDrawnThroughATurn
)
{
  SRig rig;
  rig.place = MovesThenTurns(30);
  const SEffectGaps gaps = EffectGaps(rig, 20, 60);
  RecordProperty("leadMean", std::to_string(gaps.leadMean));
  RecordProperty("leadMost", std::to_string(gaps.leadMost));
  RecordProperty("dataMean", std::to_string(gaps.dataMean));
  RecordProperty("dataMost", std::to_string(gaps.dataMost));
  EXPECT_LT(gaps.leadMean, 0.25f * gaps.dataMean) << "lead " << gaps.leadMean << ", data " << gaps.dataMean;
  EXPECT_LT(gaps.leadMost, gaps.dataMost) << "lead " << gaps.leadMost << ", data " << gaps.dataMost;
}

TEST(
  OwnUnitPredictor,
  TurnsTowardsTheTargetAtItsTurnRate
)
{
  COwnUnitPredictor predictor;
  SPredictMotion motion = Tank();
  motion.turnRateDegrees = 90.0f; // 9 degrees a beat
  for (std::int32_t beat = 0; beat <= 5; ++beat) {
    predictor.OnServerTransform(beat, kTank, At(0.0f, 0.0f), motion); // facing +z
    predictor.EndServerBeat(beat);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.x = 50.0f; // due +x: a quarter turn
  command.expectedBeat = 6;
  predictor.OnCommandSent(command);
  // The move starts the predictor's reaction after the order's beat (2 beats before any was measured).
  const std::int32_t start = 6 + predictor.ReactionBeats();
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, start, at));
  EXPECT_NEAR(YawOf(at), 9.0f * 3.14159265f / 180.0f, 1e-3f);
  ASSERT_TRUE(predictor.RawAt(kTank, start + 9, at));
  EXPECT_NEAR(YawOf(at), 3.14159265f * 0.5f, 1e-3f);
  // It drives on while it turns (an arc), so its first beat goes mostly the way it faced.
  SSynthTransform early;
  ASSERT_TRUE(predictor.RawAt(kTank, start, early));
  EXPECT_GT(early.pz, 0.25f);
  EXPECT_LT(early.px, 0.1f);
  ASSERT_TRUE(predictor.RawAt(kTank, start + 19, at));
  EXPECT_GT(at.px, 1.0f);
}

TEST(
  OwnUnitPredictor,
  StopsAtTheTarget
)
{
  COwnUnitPredictor predictor;
  for (std::int32_t beat = 0; beat <= 2; ++beat) {
    predictor.OnServerTransform(beat, kTank, At(0.0f, 0.0f), Tank());
    predictor.EndServerBeat(beat);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.z = 2.0f;
  command.expectedBeat = 3;
  predictor.OnCommandSent(command);
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 30, at));
  EXPECT_NEAR(at.pz, 2.0f, 1e-3f);
  EXPECT_NEAR(at.px, 0.0f, 1e-3f);
}

TEST(
  OwnUnitPredictor,
  AnswersPairWithCommandsInOrder
)
{
  COwnUnitPredictor predictor;
  predictor.OnServerTransform(0, kTank, At(0.0f, 0.0f), Tank());
  predictor.EndServerBeat(0);
  COwnUnitPredictor::SSentCommand other; // not a move (a build, a pause): still pairs with its answer
  predictor.OnCommandSent(other);
  COwnUnitPredictor::SSentCommand move;
  move.move = true;
  move.ids = {kTank};
  move.x = 10.0f;
  move.expectedBeat = 3;
  predictor.OnCommandSent(move);
  predictor.OnCommandAnswered(std::nullopt); // the first is refused: the move must stay
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 10, at));
  EXPECT_GT(at.px, 0.5f);
  predictor.OnCommandAnswered(4);
  predictor.OnCommandAnswered(5); // one too many
  EXPECT_EQ(predictor.Stats().answerOrderLost, 1u);
}

TEST(
  OwnUnitPredictor,
  AGroupKeepsItsShapePulledInAroundTheClick
)
{
  constexpr std::uint32_t kLeft = 0x00100002u;
  constexpr std::uint32_t kRight = 0x00100003u;
  COwnUnitPredictor predictor;
  for (std::int32_t beat = 0; beat <= 2; ++beat) {
    predictor.OnServerTransform(beat, kLeft, At(-10.0f, 0.0f), Tank());
    predictor.OnServerTransform(beat, kRight, At(10.0f, 0.0f), Tank());
    predictor.EndServerBeat(beat);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kLeft, kRight};
  command.z = 100.0f;
  command.expectedBeat = 3;
  predictor.OnCommandSent(command);
  // 20 units apart, pulled in to 2.5 * sqrt(2) each side of the click.
  const float radius = 2.5f * std::sqrt(2.0f);
  SSynthTransform left;
  SSynthTransform right;
  ASSERT_TRUE(predictor.RawAt(kLeft, 3 + 32, left));
  ASSERT_TRUE(predictor.RawAt(kRight, 3 + 32, right));
  // 32 beats at 3 per second is 9.6 units of travel: on the way, each heading for its own point.
  const float leftHeading = std::atan2(left.px - -10.0f, left.pz);
  EXPECT_NEAR(leftHeading, std::atan2(-radius - -10.0f, 100.0f), 0.02f);
  EXPECT_NEAR(left.px, -right.px, 1e-3f);
}

// A commander walking at full speed is sent the other way, twice; the server takes each order at once but its data
// shows the unit going straight on for three more beats before it brakes (the sim starts a move a few beats after the
// order goes in). The predictor measures that start from the first order; on the second the shown unit brakes and
// turns from the click on, doesn't run straight on meanwhile (carried on from the newest view, it did until the
// server's turn came, as late as with no prediction at all), and the server's turn doesn't make it jump.
TEST(
  OwnUnitPredictor,
  AWalkingUnitTurnsAtOnceAndTheServersLaterStartDoesNotJump
)
{
  constexpr float kCommanderSpeed = 1.7f;
  constexpr float kAcceleration = 1.7f;
  constexpr std::int32_t kReaction = 3;
  constexpr std::int32_t kFirstClick = 40;
  constexpr std::int32_t kSecondClick = 100;
  // The server: full speed along +x; its step changes kReaction beats after each order's beat (kFirstClick + 2: back
  // to x = -1000; kSecondClick + 2: on to x = 1000). It turns at its turn rate and brakes while facing away, as the
  // engine's steering and the prediction's model do, so what the test checks is when the move starts.
  const auto serverAt = [](const std::int32_t beat) {
    float x = 0.0f;
    float z = 0.0f;
    float facing = 3.14159265f * 0.5f; // +x
    float speed = kCommanderSpeed;
    for (std::int32_t b = 1; b <= beat; ++b) {
      const bool back = b >= kFirstClick + 2 + kReaction && b < kSecondClick + 2 + kReaction;
      const bool steered = b >= kFirstClick + 2 + kReaction;
      if (steered) {
        const float targetX = back ? -1000.0f : 1000.0f;
        const float wanted = std::atan2(targetX - x, -z);
        float turn = wanted - facing;
        while (turn > 3.14159265f) {
          turn -= 2.0f * 3.14159265f;
        }
        while (turn < -3.14159265f) {
          turn += 2.0f * 3.14159265f;
        }
        const float most = 9.0f * 3.14159265f / 180.0f; // 90 degrees a second
        facing += std::clamp(turn, -most, most);
        float off = wanted - facing;
        while (off > 3.14159265f) {
          off -= 2.0f * 3.14159265f;
        }
        while (off < -3.14159265f) {
          off += 2.0f * 3.14159265f;
        }
        const float target = std::abs(off) > 3.14159265f * 0.5f ? kCommanderSpeed * 0.1f : kCommanderSpeed;
        speed = std::clamp(target, speed - kAcceleration * 0.1f, speed + kAcceleration * 0.1f);
      }
      x += std::sin(facing) * speed * 0.1f;
      z += std::cos(facing) * speed * 0.1f;
    }
    SSynthTransform t = At(x, z);
    t.qw = std::cos(facing * 0.5f);
    t.qy = std::sin(facing * 0.5f);
    return t;
  };
  SRig rig;
  rig.lead = 4; // the driver's depth and the order's way to the server; the predictor's reaction comes on top
  rig.leadsReaction = true;
  rig.motion.maxSpeed = kCommanderSpeed;
  rig.motion.acceleration = kAcceleration;
  rig.motion.brake = 0.0f;
  rig.motion.turnRateDegrees = 90.0f;
  rig.place = serverAt;
  const auto click = [&rig](const std::int32_t at, const float x) {
    COwnUnitPredictor::SSentCommand command;
    command.move = true;
    command.ids = {kTank};
    command.x = x;
    command.expectedBeat = at + 2;
    rig.predictor.OnCommandSent(command);
  };
  for (std::int32_t now = 3; now < kFirstClick; ++now) {
    rig.Tick(now);
  }
  click(kFirstClick, -1000.0f);
  for (std::int32_t now = kFirstClick; now < kSecondClick; ++now) {
    if (now == kFirstClick + 2) {
      rig.predictor.OnCommandAnswered(kFirstClick + 2);
    }
    rig.Tick(now);
  }
  EXPECT_EQ(rig.predictor.ReactionBeats(), kReaction);
  EXPECT_EQ(rig.predictor.Stats().reactionsMeasured, 1u);
  const float before = rig.shown.back().px - rig.shown[rig.shown.size() - 2].px;
  ASSERT_LT(before, -kCommanderSpeed * 0.1f * 0.9f) << "not walking back at full speed before the second click";
  click(kSecondClick, 1000.0f);
  const std::size_t clickTick = rig.shown.size();
  float largestStep = 0.0f;
  std::int32_t largestAt = 0;
  for (std::int32_t now = kSecondClick; now < kSecondClick + 40; ++now) {
    if (now == kSecondClick + 2) {
      rig.predictor.OnCommandAnswered(kSecondClick + 2);
    }
    rig.Tick(now);
    if (const float step = Gap(rig.shown[rig.shown.size() - 2], rig.shown.back()); step > largestStep) {
      largestStep = step;
      largestAt = now - kSecondClick;
    }
  }
  const float fullStep = kCommanderSpeed * 0.1f;
  // From the second tick after the click on, while the server's data still runs on to -x, every shown step towards
  // -x is visibly shorter than a full-speed one: it brakes and turns at once.
  for (std::size_t i = clickTick + 2; i < clickTick + 10; ++i) {
    EXPECT_GT(rig.shown[i].px - rig.shown[i - 1].px, -fullStep * 0.9f)
      << "tick " << i - clickTick << " after the click";
  }
  EXPECT_LE(largestStep, fullStep * 1.5f) << "a correction jumped, tick " << largestAt << " after the click";
  EXPECT_EQ(rig.predictor.Stats().snaps, 0u);
  // In the end it stands where the server has it at the led beat.
  const std::int32_t lastNow = kSecondClick + 39;
  const std::int32_t led = lastNow - rig.latency - rig.depth + rig.lead + rig.predictor.ReactionBeats();
  EXPECT_NEAR(rig.shown.back().px, rig.place(led).px, 0.05f);
}

// Two commanders moved together: the client guesses each one's place around the target (its offset from the group's
// middle), but the sim lays the formation out its own way, and keeps its spacing by slowing a unit for a beat now and
// then. Once the server's data shows them going, each is shown as the data moves it: no stall, no jump, and it stops
// where the server stops it, not at the guess.
TEST(
  OwnUnitPredictor,
  AGroupFollowsTheServersFormationWithoutStallsOrJumps
)
{
  constexpr std::uint32_t kOther = 0x00100002u;
  constexpr std::int32_t kClick = 20;
  constexpr std::int32_t kApplied = 22;
  constexpr std::int32_t kStart = kApplied + 2; // the sim's path search and turn
  constexpr std::int32_t kLatency = 2;
  constexpr std::int32_t kDepth = 2;
  constexpr std::int32_t kLead = 5;
  constexpr float kCommanderSpeed = 1.7f;
  SPredictMotion commander = Tank();
  commander.maxSpeed = kCommanderSpeed;
  commander.acceleration = 1.7f;
  commander.brake = 0.0f;
  commander.turnRateDegrees = 90.0f;
  // Starts (0, 0) and (0, 4) facing +x, sent to (12, 2): guessed at (12, 0) and (12, 4); the sim's slots are 2.5
  // further out on each side. A full step is 0.17; every fifth beat the sim holds a unit to 0.155 (its spacing), and
  // it brakes at its acceleration into the slot.
  const auto pathTo = [&](const float x0, const float z0, const float x1, const float z1) {
    std::vector<SSynthTransform> beats;
    float x = x0;
    float z = z0;
    float speed = 0.0f; // per beat
    const float yaw = std::atan2(x1 - x0, z1 - z0);
    for (std::int32_t beat = 0; beat < 300; ++beat) {
      if (beat > kStart) {
        const float left = std::hypot(x1 - x, z1 - z);
        const float brakeTo = std::sqrt(2.0f * 0.017f * left); // per beat, braking 0.017 a beat
        float target = std::min(kCommanderSpeed * 0.1f, brakeTo);
        if (beat % 5 == 0) {
          target = std::min(target, 0.155f);
        }
        speed = std::clamp(target, speed - 0.017f, speed + 0.017f);
        const float move = std::min(speed, left);
        if (left > 1e-6f) {
          x += (x1 - x) / left * move;
          z += (z1 - z) / left * move;
        }
      }
      SSynthTransform t = At(x, z);
      const float face = beat > kStart ? yaw : 3.14159265f * 0.5f;
      t.qw = std::cos(face * 0.5f);
      t.qy = std::sin(face * 0.5f);
      beats.push_back(t);
    }
    return beats;
  };
  const std::vector<SSynthTransform> first = pathTo(0.0f, 0.0f, 12.0f, -2.5f);
  const std::vector<SSynthTransform> second = pathTo(0.0f, 4.0f, 12.0f, 6.5f);

  COwnUnitPredictor predictor;
  std::int32_t fed = -1;
  std::vector<SSynthTransform> shownFirst;
  std::vector<SSynthTransform> shownSecond;
  const auto tick = [&](const std::int32_t now) {
    const std::int32_t newest = now - kLatency;
    while (fed < newest) {
      ++fed;
      predictor.OnServerTransform(fed, kTank, first[static_cast<std::size_t>(fed)], commander);
      predictor.OnServerTransform(fed, kOther, second[static_cast<std::size_t>(fed)], commander);
      predictor.EndServerBeat(fed);
    }
    predictor.BeginDisplay(newest - kDepth, kLead + predictor.ReactionBeats(), true);
    SSynthTransform last;
    SSynthTransform cur;
    ASSERT_TRUE(predictor.Display(kTank, last, cur));
    shownFirst.push_back(cur);
    ASSERT_TRUE(predictor.Display(kOther, last, cur));
    shownSecond.push_back(cur);
  };
  for (std::int32_t now = 3; now < kClick; ++now) {
    tick(now);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank, kOther};
  command.x = 12.0f;
  command.z = 2.0f;
  command.expectedBeat = kApplied;
  predictor.OnCommandSent(command);
  for (std::int32_t now = kClick; now < kClick + 160; ++now) {
    if (now == kClick + 2) {
      predictor.OnCommandAnswered(kApplied);
    }
    tick(now);
  }
  for (const std::vector<SSynthTransform>* shown : {&shownFirst, &shownSecond}) {
    // A stall is a tick whose step is under a quarter of its neighbours' (while they move), a jump one over twice
    // theirs; and a commander is never drawn faster than twice its full step.
    std::int32_t stalls = 0;
    std::int32_t jumps = 0;
    float largest = 0.0f;
    for (std::size_t i = 2; i + 1 < shown->size(); ++i) {
      const float step = Gap((*shown)[i - 1], (*shown)[i]);
      const float around = 0.5f * (Gap((*shown)[i - 2], (*shown)[i - 1]) + Gap((*shown)[i], (*shown)[i + 1]));
      stalls += around > 0.05f && step < 0.25f * around ? 1 : 0;
      jumps += around > 0.05f && step > 2.0f * around ? 1 : 0;
      largest = std::max(largest, step);
    }
    EXPECT_EQ(stalls, 0);
    EXPECT_EQ(jumps, 0);
    EXPECT_LE(largest, 2.0f * kCommanderSpeed * 0.1f);
  }
  // They end where the server has them, not at the guesses.
  EXPECT_NEAR(shownFirst.back().px, 12.0f, 0.05f);
  EXPECT_NEAR(shownFirst.back().pz, -2.5f, 0.05f);
  EXPECT_NEAR(shownSecond.back().px, 12.0f, 0.05f);
  EXPECT_NEAR(shownSecond.back().pz, 6.5f, 0.05f);
  EXPECT_EQ(predictor.Stats().snaps, 0u);
}

// The prediction gets a unit going at its blueprint acceleration, but the server has it at full speed from its first
// step (a unit already rolling, a slope): once the data shows the unit going, the prediction moves a long way ahead at
// once. The screen catches up over a few ticks, never drawing a step longer than one and a half of the unit's own
// (with a little to spare), instead of half of the whole correction in one tick.
TEST(
  OwnUnitPredictor,
  APredictionBehindTheServerCatchesUpWithoutAJump
)
{
  constexpr std::int32_t kClick = 20;
  constexpr std::int32_t kApplied = 22;
  SRig rig;
  rig.place = MovesFrom(kApplied);
  rig.motion.acceleration = 3.0f; // a second to full speed in the prediction
  for (std::int32_t now = 3; now < kClick; ++now) {
    rig.Tick(now);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.x = 100.0f;
  command.expectedBeat = kApplied;
  rig.predictor.OnCommandSent(command);
  float largestStep = 0.0f;
  for (std::int32_t now = kClick; now < kClick + 40; ++now) {
    if (now == kClick + 2) {
      rig.predictor.OnCommandAnswered(kApplied);
    }
    rig.Tick(now);
    largestStep = std::max(largestStep, Gap(rig.shown[rig.shown.size() - 2], rig.shown.back()));
  }
  EXPECT_GT(rig.predictor.Stats().corrections, 0u);
  EXPECT_LE(largestStep, kSpeed * 0.1f * 1.5f + 0.06f) << "the correction showed as a jump";
  // It catches up: in the end it stands where the server has it at the led beat.
  const std::int32_t lastNow = kClick + 39;
  EXPECT_NEAR(rig.shown.back().px, rig.place(lastNow - rig.latency - rig.depth + rig.lead).px, 0.05f);
}

namespace
{
  /**
   * A commander walking along +x at full speed is given a new order to (`goalX`, `goalZ`): the server slows it hard for
   * a few beats (the steps a game's trace showed: 0.175 down to 0.015 and back up over ten beats) while the prediction.
   */
  [[nodiscard]] std::vector<float> StepsOfACommanderSlowedByANewOrder(
    const float goalX,
    const float goalZ
  )
  {
    constexpr float kCommanderSpeed = 1.75f;
    constexpr std::int32_t kClick = 40;
    constexpr std::int32_t kSlowFrom = kClick + 1;
    static constexpr float kSlowSteps[] = {
      0.143f, 0.094f, 0.050f, 0.015f, 0.049f, 0.071f, 0.069f, 0.100f, 0.100f, 0.113f, 0.130f, 0.150f, 0.165f
    };
    constexpr float kFullStep = kCommanderSpeed * 0.1f;
    SRig rig;
    rig.latency = 1;
    rig.depth = 1;
    rig.lead = 2;
    rig.motion.maxSpeed = kCommanderSpeed;
    rig.motion.acceleration = 1.7f;
    rig.motion.brake = 0.0f;
    rig.motion.turnRateDegrees = 90.0f;
    rig.place = [&](const std::int32_t beat) {
      float x = 0.0f;
      for (std::int32_t b = 1; b <= beat; ++b) {
        const std::int32_t i = b - kSlowFrom;
        x += i >= 0 && i < static_cast<std::int32_t>(std::size(kSlowSteps)) ? kSlowSteps[i] : kFullStep;
      }
      SSynthTransform t = At(x, 0.0f);
      const float yaw = 3.14159265f * 0.5f;
      t.qw = std::cos(yaw * 0.5f);
      t.qy = std::sin(yaw * 0.5f);
      return t;
    };
    for (std::int32_t now = 3; now < kClick; ++now) {
      rig.Tick(now);
    }
    COwnUnitPredictor::SSentCommand command;
    command.move = true;
    command.ids = {kTank};
    command.x = goalX;
    command.z = goalZ;
    command.expectedBeat = kSlowFrom;
    rig.predictor.OnCommandSent(command);
    const std::size_t from = rig.shown.size();
    for (std::int32_t now = kClick; now < kClick + 30; ++now) {
      if (now == kClick + 2) {
        rig.predictor.OnCommandAnswered(kSlowFrom);
      }
      rig.Tick(now);
    }
    // Each tick's step on the ground, negative when it goes against the tick before's.
    std::vector<float> steps;
    for (std::size_t i = from; i < rig.shown.size(); ++i) {
      const float sx = rig.shown[i].px - rig.shown[i - 1].px;
      const float sz = rig.shown[i].pz - rig.shown[i - 1].pz;
      const float px = rig.shown[i - 1].px - rig.shown[i - 2].px;
      const float pz = rig.shown[i - 1].pz - rig.shown[i - 2].pz;
      steps.push_back(std::copysign(std::hypot(sx, sz), sx * px + sz * pz));
    }
    return steps;
  }

  void ExpectNoStallAndNoStepBack(
    const std::vector<float>& steps
  )
  {
    for (std::size_t i = 1; i + 1 < steps.size(); ++i) {
      const float around = 0.5f * (steps[i - 1] + steps[i + 1]);
      if (around > 0.03f) {
        EXPECT_GE(steps[i], 0.25f * around) << "stood still at tick " << i;
      }
    }
    EXPECT_GT(*std::min_element(steps.begin(), steps.end()), 0.0f) << "stepped back";
  }
} // namespace

// The order's point lies on along its way: the screen slows and gets going with the server and never stands still for
// a tick on the way.
TEST(
  OwnUnitPredictor,
  ACommanderSlowedByANewOrderDoesNotStopForATickOnScreen
)
{
  ExpectNoStallAndNoStepBack(StepsOfACommanderSlowedByANewOrder(200.0f, 0.0f));
}

// The order's point lies to its side: the server walks it on in an arc while it turns, slowly at first, and the screen
// doesn't stop it dead or step it back either.
TEST(
  OwnUnitPredictor,
  ACommanderTurnedToItsSideDoesNotStopForATickOnScreen
)
{
  ExpectNoStallAndNoStepBack(StepsOfACommanderSlowedByANewOrder(0.0f, 200.0f));
}

// A unit on its way with an order far ahead is moved 50 units on along its way at once (a teleport) and walks on: the
// screen snaps there and then draws the unit's own steps, instead of holding the snap's length as a step to slow from.
TEST(
  OwnUnitPredictor,
  AStepAfterASnapIsTheUnitsOwn
)
{
  constexpr std::int32_t kClick = 10;
  constexpr std::int32_t kJump = 30;
  SRig rig;
  rig.place = [](const std::int32_t beat) {
    const float x = kSpeed * 0.1f * static_cast<float>(beat) + (beat >= kJump ? 50.0f : 0.0f);
    SSynthTransform t = At(x, 0.0f);
    const float yaw = 3.14159265f * 0.5f;
    t.qw = std::cos(yaw * 0.5f);
    t.qy = std::sin(yaw * 0.5f);
    return t;
  };
  for (std::int32_t now = 3; now < kClick; ++now) {
    rig.Tick(now);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.x = 1000.0f;
  command.expectedBeat = kClick + 2;
  rig.predictor.OnCommandSent(command);
  for (std::int32_t now = kClick; now < kJump + 20; ++now) {
    if (now == kClick + 2) {
      rig.predictor.OnCommandAnswered(kClick + 2);
    }
    rig.Tick(now);
  }
  EXPECT_GT(rig.predictor.Stats().snaps, 0u);
  std::size_t snapTick = 0;
  for (std::size_t i = 1; i < rig.shown.size(); ++i) {
    if (snapTick == 0 && Gap(rig.shown[i - 1], rig.shown[i]) > 10.0f) {
      snapTick = i;
    }
  }
  ASSERT_GT(snapTick, 0u);
  for (std::size_t i = snapTick + 1; i < rig.shown.size(); ++i) {
    EXPECT_LE(Gap(rig.shown[i - 1], rig.shown[i]), kSpeed * 0.1f * 1.6f) << "tick " << i;
  }
}

// Issue #795: the server's path runs 2 units to the side of where the unit was shown going (its pathing moved it). The
// correction fades over a few ticks; meanwhile the unit is drawn facing the way it is drawn moving, not driving across
// its own facing, which looked like sliding sideways.
TEST(
  OwnUnitPredictor,
  ACorrectionTurnsTheUnitWithItsDrawnPathInsteadOfSlidingIt
)
{
  SRig rig;
  constexpr std::int32_t kSideStep = 40;
  const auto straight = MovesFrom(0);
  rig.place = [&](const std::int32_t beat) {
    SSynthTransform t = straight(beat);
    if (beat >= kSideStep) {
      t.pz += 2.0f;
    }
    return t;
  };
  for (std::int32_t now = 3; now < kSideStep + 20; ++now) {
    rig.Tick(now);
  }
  const auto wrap = [](float radians) {
    while (radians > 3.14159265f) {
      radians -= 6.2831853f;
    }
    while (radians < -3.14159265f) {
      radians += 6.2831853f;
    }
    return radians;
  };
  const float fullStep = kSpeed * 0.1f;
  std::size_t sideways = 0; // ticks drawn moving off the straight line
  for (std::size_t i = 1; i < rig.shown.size(); ++i) {
    const float dx = rig.shown[i].px - rig.shown[i - 1].px;
    const float dz = rig.shown[i].pz - rig.shown[i - 1].pz;
    if (std::hypot(dx, dz) < 0.3f * fullStep || dx <= 0.0f) { // a step drawn back doesn't turn it
      continue;
    }
    sideways += std::abs(dz) > 0.05f * fullStep ? 1u : 0u;
    EXPECT_NEAR(wrap(YawOf(rig.shown[i]) - std::atan2(dx, dz)), 0.0f, 0.02f) << "tick " << i;
  }
  EXPECT_GT(sideways, 0u); // the correction was drawn over ticks, not snapped
}

// Issue #795, with a turn rate: the drawn facing turns toward the drawn path no faster than the unit turns, and once
// the correction has been drawn it faces the way it moves again.
TEST(
  OwnUnitPredictor,
  ACorrectionTurnsTheUnitAtItsTurnRate
)
{
  SRig rig;
  rig.motion.turnRateDegrees = 90.0f;
  constexpr std::int32_t kSideStep = 40;
  const auto straight = MovesFrom(0);
  rig.place = [&](const std::int32_t beat) {
    SSynthTransform t = straight(beat);
    if (beat >= kSideStep) {
      t.pz += 2.0f;
    }
    return t;
  };
  for (std::int32_t now = 3; now < kSideStep + 30; ++now) {
    rig.Tick(now);
  }
  const float most = 90.0f * 3.14159265f / 180.0f * 0.1f;
  for (std::size_t i = 1; i < rig.shown.size(); ++i) {
    const float turned = std::remainder(YawOf(rig.shown[i]) - YawOf(rig.shown[i - 1]), 6.2831853f);
    EXPECT_LE(std::abs(turned), most + 1e-3f) << "tick " << i;
  }
  const SSynthTransform& end = rig.shown.back();
  const SSynthTransform& before = rig.shown[rig.shown.size() - 2];
  EXPECT_NEAR(std::remainder(YawOf(end) - std::atan2(end.px - before.px, end.pz - before.pz), 6.2831853f), 0.0f, 0.02f);
}

// Issue #795: a unit that stops while a correction still turns it doesn't snap back to its old heading: the turn fades
// with the rest of the correction.
TEST(
  OwnUnitPredictor,
  AUnitStoppingDuringACorrectionDoesNotSnapItsFacing
)
{
  SRig rig;
  rig.motion.turnRateDegrees = 90.0f;
  constexpr std::int32_t kSideStep = 40;
  constexpr std::int32_t kStop = 43;
  const auto straight = MovesFrom(0);
  rig.place = [&](const std::int32_t beat) {
    SSynthTransform t = straight(std::min(beat, kStop));
    if (beat >= kSideStep) {
      t.pz += 2.0f;
    }
    return t;
  };
  for (std::int32_t now = 3; now < kStop + 30; ++now) {
    rig.Tick(now);
  }
  const float most = 90.0f * 3.14159265f / 180.0f * 0.1f;
  for (std::size_t i = 1; i < rig.shown.size(); ++i) {
    const float turned = std::remainder(YawOf(rig.shown[i]) - YawOf(rig.shown[i - 1]), 6.2831853f);
    EXPECT_LE(std::abs(turned), most + 1e-3f) << "tick " << i;
  }
}

TEST(
  OwnUnitPredictor,
  ACarriedOnUnitFollowsTheServersRouteRoundACorner
)
{
  // Issue #795: the server's navigator turns the unit left at x = 9; carried on, it went straight on along +x.
  COwnUnitPredictor predictor;
  const auto place = MovesFrom(0);
  for (std::int32_t beat = 0; beat <= 20; ++beat) {
    predictor.OnServerTransform(beat, kTank, place(beat), Tank());
    if (beat == 20) {
      const std::array<float, 2> corners[] = {{9.0f, 0.0f}, {9.0f, 6.0f}};
      predictor.OnServerPath(beat, kTank, corners);
    }
    predictor.EndServerBeat(beat);
  }
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 40, at)); // 6 units on from (6, 0)
  EXPECT_GT(at.pz, 2.0f);
  EXPECT_GT(at.px, 7.0f);
  EXPECT_LT(at.px, 9.5f);
  // It stops at the route's end.
  ASSERT_TRUE(predictor.RawAt(kTank, 20 + 32, at));
  EXPECT_NEAR(at.px, 9.0f, 0.6f);
  EXPECT_NEAR(at.pz, 6.0f, 0.05f);
  EXPECT_EQ(predictor.Stats().paths, 1u);

  // The route goes when the server clears it: carried on along +x again.
  predictor.OnServerTransform(21, kTank, place(21), Tank());
  predictor.OnServerPath(21, kTank, {});
  predictor.EndServerBeat(21);
  ASSERT_TRUE(predictor.RawAt(kTank, 41, at));
  EXPECT_NEAR(at.pz, 0.0f, 1e-3f);
  EXPECT_GT(at.px, 11.0f);
}

TEST(
  OwnUnitPredictor,
  AnOrdersUnitFollowsOnlyARouteSentAfterTheOrderWentIn
)
{
  COwnUnitPredictor predictor;
  for (std::int32_t beat = 0; beat <= 4; ++beat) {
    predictor.OnServerTransform(beat, kTank, At(0.0f, 0.0f), Tank());
    if (beat == 2) {
      // A route from before the order: not the order's.
      const std::array<float, 2> old[] = {{-5.0f, 0.0f}};
      predictor.OnServerPath(beat, kTank, old);
    }
    predictor.EndServerBeat(beat);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.z = 6.0f;
  command.expectedBeat = 5;
  predictor.OnCommandSent(command);
  predictor.OnCommandAnswered(5);
  for (std::int32_t beat = 5; beat <= 7; ++beat) {
    predictor.OnServerTransform(beat, kTank, At(0.0f, 0.0f), Tank());
    predictor.EndServerBeat(beat);
  }
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 12, at));
  EXPECT_NEAR(at.px, 0.0f, 1e-3f) << "it went for the old route's point";
  EXPECT_GT(at.pz, 0.5f);

  // The order's route, round something on its way to (0, 6): it steers at the first corner instead of straight on.
  predictor.OnServerTransform(8, kTank, At(0.0f, 0.0f), Tank());
  const std::array<float, 2> corners[] = {{3.0f, 3.0f}, {0.0f, 6.0f}};
  predictor.OnServerPath(8, kTank, corners);
  predictor.EndServerBeat(8);
  ASSERT_TRUE(predictor.RawAt(kTank, 13, at));
  EXPECT_GT(at.px, 0.5f);
  ASSERT_TRUE(predictor.RawAt(kTank, 8 + 32, at));
  EXPECT_NEAR(at.px, 0.0f, 0.05f);
  EXPECT_NEAR(at.pz, 6.0f, 0.05f);
}

TEST(
  OwnUnitPredictor,
  ARouteThatComesBeforeItsUnitIsKeptForIt
)
{
  // The server sends a route once; one for a unit the client doesn't hold yet waits for its first transform.
  COwnUnitPredictor predictor;
  const std::array<float, 2> corners[] = {{0.0f, 3.0f}};
  predictor.OnServerPath(0, kTank, corners);
  EXPECT_EQ(predictor.Stats().pathsUnknown, 1u);
  predictor.OnServerTransform(0, kTank, At(0.0f, 0.0f), Tank());
  predictor.EndServerBeat(0);
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 30, at));
  EXPECT_NEAR(at.px, 0.0f, 1e-3f);
  EXPECT_NEAR(at.pz, 3.0f, 0.05f);
}

TEST(
  OwnUnitPredictor,
  AMoveNotInTheDataYetGoesByTheRouteTheClientGuessed
)
{
  // Issue #795: before the server's data has the order, the unit went straight at its point; with a route the client
  // guessed round something in the way, it goes by that route.
  const auto run = [](const bool withPlanner) {
    COwnUnitPredictor predictor;
    if (withPlanner) {
      predictor.SetRoutePlanner([](std::uint32_t, float, float, float, float, std::vector<std::array<float, 2>>& out) {
        out = {{3.0f, 3.0f}, {0.0f, 6.0f}};
      });
    }
    for (std::int32_t beat = 0; beat <= 2; ++beat) {
      predictor.OnServerTransform(beat, kTank, At(0.0f, 0.0f), Tank());
      predictor.EndServerBeat(beat);
    }
    COwnUnitPredictor::SSentCommand command;
    command.move = true;
    command.ids = {kTank};
    command.z = 6.0f;
    command.expectedBeat = 3;
    predictor.OnCommandSent(command);
    SSynthTransform early;
    SSynthTransform end;
    EXPECT_TRUE(predictor.RawAt(kTank, 3 + predictor.ReactionBeats() + 4, early));
    EXPECT_TRUE(predictor.RawAt(kTank, 34, end));
    return std::make_pair(early, predictor.Stats().routesGuessed);
  };
  const auto [straight, none] = run(false);
  EXPECT_NEAR(straight.px, 0.0f, 1e-3f);
  EXPECT_EQ(none, 0u);
  const auto [round, guessed] = run(true);
  EXPECT_GT(round.px, 0.5f);
  EXPECT_EQ(guessed, 1u);
}

TEST(
  OwnUnitPredictor,
  AUnitTheDataShowsOffItsRouteIsCarriedOnNotSteeredBack
)
{
  // Issue #795: the server moves the unit along +x while its route's next corner lies back past its left (a fast unit
  // circling in a group, one pushed in a crowd): the data, not the route, says where it goes next.
  COwnUnitPredictor predictor;
  const auto place = MovesFrom(0);
  for (std::int32_t beat = 0; beat <= 20; ++beat) {
    predictor.OnServerTransform(beat, kTank, place(beat), Tank());
    if (beat == 20) {
      const std::array<float, 2> corners[] = {{2.0f, 8.0f}, {0.0f, 12.0f}};
      predictor.OnServerPath(beat, kTank, corners);
    }
    predictor.EndServerBeat(beat);
  }
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 25, at));
  EXPECT_GT(at.px, place(20).px + 1.0f);
  EXPECT_NEAR(at.pz, 0.0f, 0.05f);

  // Switched off, it is steered round onto the route.
  COwnUnitPredictor routeAlways;
  SPredictConfig config;
  config.routeWhileFollowed = false;
  routeAlways.SetConfig(config);
  for (std::int32_t beat = 0; beat <= 20; ++beat) {
    routeAlways.OnServerTransform(beat, kTank, place(beat), Tank());
    if (beat == 20) {
      const std::array<float, 2> corners[] = {{2.0f, 8.0f}, {0.0f, 12.0f}};
      routeAlways.OnServerPath(beat, kTank, corners);
    }
    routeAlways.EndServerBeat(beat);
  }
  ASSERT_TRUE(routeAlways.RawAt(kTank, 25, at));
  EXPECT_GT(at.pz, 0.2f);
}

TEST(
  OwnUnitPredictor,
  AUnitAtARoutesCornerTakesTheBendBeforeItHasTurned
)
{
  // Issue #795: the unit has just reached a corner (0.5 ahead) where its route turns left by 90 degrees; it hasn't
  // turned yet, and still counts as on the route: it takes the bend instead of being carried straight on.
  COwnUnitPredictor predictor;
  const auto place = MovesFrom(0);
  for (std::int32_t beat = 0; beat <= 20; ++beat) {
    predictor.OnServerTransform(beat, kTank, place(beat), Tank());
    if (beat == 20) {
      const std::array<float, 2> corners[] = {{6.5f, 0.0f}, {6.5f, 6.0f}};
      predictor.OnServerPath(beat, kTank, corners);
    }
    predictor.EndServerBeat(beat);
  }
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 30, at));
  EXPECT_GT(at.pz, 1.5f);
  EXPECT_LT(at.px, 7.0f);
}

TEST(
  OwnUnitPredictor,
  TheServersRouteHoldsBeforeTheDataShowsTheUnitTurning
)
{
  // Issue #795: walking +x, the unit is ordered north and the server's route goes round the left first. The data holds
  // the order but not yet the unit's turn, so its motion is the old one: the route is followed, not judged off it.
  COwnUnitPredictor predictor;
  const auto place = MovesFrom(0);
  for (std::int32_t beat = 0; beat <= 20; ++beat) {
    predictor.OnServerTransform(beat, kTank, place(beat), Tank());
    predictor.EndServerBeat(beat);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.x = 6.0f;
  command.z = 12.0f;
  command.expectedBeat = 21;
  predictor.OnCommandSent(command);
  predictor.OnCommandAnswered(21);
  for (std::int32_t beat = 21; beat <= 22; ++beat) {
    predictor.OnServerTransform(beat, kTank, place(beat), Tank());
    if (beat == 22) {
      const std::array<float, 2> corners[] = {{2.0f, 6.0f}, {6.0f, 12.0f}};
      predictor.OnServerPath(beat, kTank, corners);
    }
    predictor.EndServerBeat(beat);
  }
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 30, at));
  // West of x = 6, towards the route's first corner (after the 2 beats it takes to react, at x = 6.6); steered straight
  // north or carried on, it stays at x >= 6.6.
  EXPECT_LT(at.px, 6.0f);
  EXPECT_GT(at.pz, 1.0f);
}

TEST(
  OwnUnitPredictor,
  AUnitOffTheServersRouteIsNotSentBackToTheGuessedOne
)
{
  // Issue #795: the client guessed a route round the south; the server's goes round the north, and the data shows the
  // unit going straight east at its point, off both. It is carried on by its motion, not steered along the stale guess.
  COwnUnitPredictor predictor;
  predictor.SetRoutePlanner([](std::uint32_t, float, float, float, float, std::vector<std::array<float, 2>>& out) {
    out = {{12.0f, -8.0f}, {30.0f, 0.0f}};
  });
  const auto place = MovesFrom(0);
  for (std::int32_t beat = 0; beat <= 20; ++beat) {
    predictor.OnServerTransform(beat, kTank, place(beat), Tank());
    predictor.EndServerBeat(beat);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.x = 30.0f;
  command.z = 0.0f;
  command.expectedBeat = 21;
  predictor.OnCommandSent(command);
  predictor.OnCommandAnswered(21);
  for (std::int32_t beat = 21; beat <= 35; ++beat) {
    predictor.OnServerTransform(beat, kTank, place(beat), Tank());
    if (beat == 22) {
      const std::array<float, 2> corners[] = {{14.0f, 8.0f}, {30.0f, 0.0f}};
      predictor.OnServerPath(beat, kTank, corners);
    }
    predictor.EndServerBeat(beat);
  }
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 41, at));
  EXPECT_NEAR(at.pz, 0.0f, 0.2f);
  EXPECT_GT(at.px, place(35).px + 1.0f);
}

TEST(
  OwnUnitPredictor,
  AUnitTheServerHoldsStillIsNotWalkedAlongItsRoute
)
{
  // Issue #795: no order of ours, a route from the server, and the data holding the unit still (blocked, waiting in a
  // crowd): it stays where the data has it instead of sliding off along the route.
  COwnUnitPredictor predictor;
  for (std::int32_t beat = 0; beat <= 20; ++beat) {
    predictor.OnServerTransform(beat, kTank, At(4.0f, 0.0f), Tank());
    if (beat == 10) {
      const std::array<float, 2> corners[] = {{4.0f, 6.0f}, {10.0f, 6.0f}};
      predictor.OnServerPath(beat, kTank, corners);
    }
    predictor.EndServerBeat(beat);
  }
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 28, at));
  EXPECT_NEAR(at.px, 4.0f, 0.05f);
  EXPECT_NEAR(at.pz, 0.0f, 0.05f);
}

TEST(
  OwnUnitPredictor,
  TheServersRouteTakesOverFromTheGuessedOne
)
{
  COwnUnitPredictor predictor;
  predictor.SetRoutePlanner([](std::uint32_t, float, float, float, float, std::vector<std::array<float, 2>>& out) {
    out = {{-3.0f, 3.0f}, {0.0f, 6.0f}}; // round the left
  });
  for (std::int32_t beat = 0; beat <= 2; ++beat) {
    predictor.OnServerTransform(beat, kTank, At(0.0f, 0.0f), Tank());
    predictor.EndServerBeat(beat);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.z = 6.0f;
  command.expectedBeat = 3;
  predictor.OnCommandSent(command);
  predictor.OnCommandAnswered(3);
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 9, at));
  EXPECT_LT(at.px, -0.5f); // the guess
  // The server's route goes round the right: it wins.
  for (std::int32_t beat = 3; beat <= 4; ++beat) {
    predictor.OnServerTransform(beat, kTank, At(0.0f, 0.0f), Tank());
    if (beat == 4) {
      const std::array<float, 2> corners[] = {{3.0f, 3.0f}, {0.0f, 6.0f}};
      predictor.OnServerPath(beat, kTank, corners);
    }
    predictor.EndServerBeat(beat);
  }
  ASSERT_TRUE(predictor.RawAt(kTank, 10, at));
  EXPECT_GT(at.px, 0.5f);
}

TEST(
  OwnUnitPredictor,
  AUnitPastAGuessedCornerGoesOnFromTheLegItIsOn
)
{
  // The route was guessed from (0, 0) by (3, 3) to (0, 6); the data then shows the unit at (1.5, 4.5), on the second
  // leg. It goes on towards (0, 6), not back to (3, 3).
  COwnUnitPredictor predictor;
  predictor.SetRoutePlanner([](std::uint32_t, float, float, float, float, std::vector<std::array<float, 2>>& out) {
    out = {{3.0f, 3.0f}, {0.0f, 6.0f}};
  });
  for (std::int32_t beat = 0; beat <= 2; ++beat) {
    predictor.OnServerTransform(beat, kTank, At(0.0f, 0.0f), Tank());
    predictor.EndServerBeat(beat);
  }
  COwnUnitPredictor::SSentCommand command;
  command.move = true;
  command.ids = {kTank};
  command.z = 6.0f;
  command.expectedBeat = 10;
  predictor.OnCommandSent(command);
  for (std::int32_t beat = 3; beat <= 4; ++beat) { // standing there: nothing to carry on before the order
    predictor.OnServerTransform(beat, kTank, At(1.5f, 4.5f), Tank());
    predictor.EndServerBeat(beat);
  }
  SSynthTransform at;
  ASSERT_TRUE(predictor.RawAt(kTank, 10 + predictor.ReactionBeats() + 3, at));
  EXPECT_LT(at.px, 1.5f);
  EXPECT_GT(at.pz, 4.5f);
}

namespace
{
  /** Issue #795: each display tick's step on the move, its angle off the drawn facing, and how the run ended. */
  struct STurnSlide
  {
    std::vector<float> slides; // degrees, ticks whose step is at least 30% of a full-speed one
    float lastGap = 0.0f;      // the drawn place against the server's at the drawn beat, at the end
    std::uint64_t held = 0;
    std::uint64_t snaps = 0;
  };
} // namespace

TEST(
  OwnUnitPredictor,
  AStandingUnitsSidewaysCorrectionIsDrawnAsItComes
)
{
  // Issue #795: holding steps to the facing is for a unit on the move. A unit the server holds still and puts a unit to
  // its side (a push in a crowd) eases there as before, instead of turning on the spot first.
  for (const bool keepsFacing : {true, false}) {
    SRig rig;
    SPredictConfig config;
    config.stepKeepsFacing = keepsFacing;
    rig.predictor.SetConfig(config);
    rig.motion.turnRateDegrees = 90.0f;
    rig.place = [](const std::int32_t beat) {
      return At(beat > 20 ? 1.5f : 0.0f, 0.0f); // facing +z (no rotation), put 1.5 to its side at beat 21
    };
    for (std::int32_t now = 3; now < 50; ++now) {
      rig.Tick(now);
    }
    EXPECT_EQ(rig.predictor.Stats().slidesHeld, 0u) << keepsFacing;
    EXPECT_LT(Gap(rig.shown.back(), At(1.5f, 0.0f)), 0.01f) << keepsFacing;
  }
}

namespace
{
  /**
   * Issue #795, the case in the issue's clip: a unit driving along +x is re-ordered twice in quick succession. The
   * scripted server takes each order 4 beats after it goes in (the predictor assumes 2 until it has measured one),
   * turns at 9 degrees a beat and slows to a third of its speed while it faces more than 30 degrees off its way, as the
   * sim's units do; the prediction drives on in an arc. Each display tick's step on the move, its angle off the drawn
   * facing.
   */
  [[nodiscard]] STurnSlide ReOrdered(
    const bool stepKeepsFacing
  )
  {
    struct SOrder
    {
      std::int32_t sentAt; // the wall beat the client sends it
      float x;
      float z;
    };
    const std::vector<SOrder> orders = {{30, 12.0f, 6.0f}, {36, 16.0f, -6.0f}};
    constexpr std::int32_t kReaction = 4;
    constexpr float kTurn = 9.0f * 3.14159265f / 180.0f;
    // The server's unit, beat by beat.
    std::vector<SSynthTransform> server;
    {
      float x = 0.0f;
      float z = 0.0f;
      float heading = 3.14159265f * 0.5f; // +x
      float tx = 1000.0f;
      float tz = 0.0f;
      for (std::int32_t beat = 0; beat <= 120; ++beat) {
        for (const SOrder& order : orders) {
          if (beat == order.sentAt + 1 + kReaction) { // goes in the beat after it is sent
            tx = order.x;
            tz = order.z;
          }
        }
        const float away = std::hypot(tx - x, tz - z);
        float speed = 0.0f;
        if (away > 0.3f) {
          float diff = std::atan2(tx - x, tz - z) - heading;
          diff = std::atan2(std::sin(diff), std::cos(diff));
          heading += std::clamp(diff, -kTurn, kTurn);
          speed = std::abs(diff) > 30.0f * 3.14159265f / 180.0f ? kSpeed * 0.1f / 3.0f : kSpeed * 0.1f;
        }
        x += speed * std::sin(heading);
        z += speed * std::cos(heading);
        SSynthTransform t = At(x, z);
        t.qw = std::cos(heading * 0.5f);
        t.qy = std::sin(heading * 0.5f);
        server.push_back(t);
      }
    }
    SRig rig;
    SPredictConfig config;
    config.stepKeepsFacing = stepKeepsFacing;
    rig.predictor.SetConfig(config);
    rig.motion.turnRateDegrees = 90.0f;
    rig.place = [&server](const std::int32_t beat) {
      return server[static_cast<std::size_t>(std::clamp(beat, 0, 120))];
    };
    STurnSlide out;
    std::size_t answered = 0;
    for (std::int32_t now = 3; now < 90; ++now) {
      for (const SOrder& order : orders) {
        if (now == order.sentAt) {
          COwnUnitPredictor::SSentCommand command;
          command.move = true;
          command.ids = {kTank};
          command.x = order.x;
          command.z = order.z;
          command.expectedBeat = now + 1;
          rig.predictor.OnCommandSent(command);
        }
      }
      // An order's answer comes with the view of the beat it went in.
      while (answered < orders.size() && now - rig.latency >= orders[answered].sentAt + 1) {
        rig.predictor.OnCommandAnswered(orders[answered].sentAt + 1);
        ++answered;
      }
      rig.Tick(now);
      const std::size_t n = rig.shown.size();
      if (n < 2) {
        continue;
      }
      const SSynthTransform& a = rig.shown[n - 2];
      const SSynthTransform& b = rig.shown[n - 1];
      const float sx = b.px - a.px;
      const float sz = b.pz - a.pz;
      if (std::hypot(sx, sz) < 0.3f * kSpeed * 0.1f) {
        continue;
      }
      float off = std::atan2(sx, sz) - YawOf(b);
      off = std::atan2(std::sin(off), std::cos(off));
      out.slides.push_back(std::abs(off) * 180.0f / 3.14159265f);
    }
    const std::int32_t drawnBeat = 89 - rig.latency - rig.depth + rig.lead;
    out.lastGap = Gap(rig.shown.back(), rig.place(drawnBeat));
    out.held = rig.predictor.Stats().slidesHeld;
    out.snaps = rig.predictor.Stats().snaps;
    return out;
  }
} // namespace

TEST(
  OwnUnitPredictor,
  AReOrderedUnitDrivesTheWayItFacesInsteadOfSliding
)
{
  // Issue #795: the server takes the orders later and turns slower than the prediction, so each view turns the drawn
  // path faster than the unit turns. The unit slid across its facing while the facing caught up; now a step that goes
  // forward keeps within 10 degrees of the facing, and the rest is drawn as the unit turns. A correction that takes it
  // back past its side is drawn as before, and there are no more of those.
  const STurnSlide held = ReOrdered(true);
  const STurnSlide before = ReOrdered(false);
  const auto forwardMost = [](const STurnSlide& run) {
    float most = 0.0f;
    for (const float slide : run.slides) {
      most = slide <= 90.0f ? std::max(most, slide) : most;
    }
    return most;
  };
  const auto backward = [](const STurnSlide& run) {
    return std::count_if(run.slides.begin(), run.slides.end(), [](const float slide) {
      return slide > 90.0f;
    });
  };
  RecordProperty("forwardHeldMost", std::to_string(forwardMost(held)));
  RecordProperty("forwardBeforeMost", std::to_string(forwardMost(before)));
  RecordProperty("backwardHeld", std::to_string(backward(held)));
  RecordProperty("backwardBefore", std::to_string(backward(before)));
  EXPECT_LE(forwardMost(held), 10.5f);
  EXPECT_GT(forwardMost(before), 30.0f); // the slide the hold removes
  EXPECT_LE(backward(held), backward(before));
  EXPECT_GT(held.held, 0u);
  EXPECT_EQ(before.held, 0u);
  // Both end where the server stops the unit, without a snap.
  EXPECT_NEAR(held.lastGap, before.lastGap, 0.01f);
  EXPECT_EQ(held.snaps, 0u);
}
