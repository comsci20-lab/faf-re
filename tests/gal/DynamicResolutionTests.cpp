// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// scfa/gal/backends/common/DynamicResolution.h (ren_RenderScaleFps): the share of the view the world is drawn at
// follows the frame rate. Checked against a simple card whose work grows with the pixel count: the share settles
// where the frame rate holds, never leaves its limits, stays put when the processor is the limit or one frame
// stalls, and comes back when the load goes.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>

#include "scfa/gal/backends/common/DynamicResolution.h"

namespace
{
  using scfa::gal::DynamicResolution;

  // A card: `fixedMs` of work at any resolution plus `pixelMs` at full size, a frame thread that needs `cpuMs`, and
  // a frame limit of `limitMs` a frame (0: none).
  struct Machine
  {
    float fixedMs = 3.0f;
    float pixelMs = 24.0f;
    float cpuMs = 5.0f;
    float limitMs = 0.0f;
    float displayMs = 0.0f; // a display that paces the frames: the frame thread waits on the card's fence all the same
  };

  struct Frame
  {
    float ms = 0.0f;
    float waitMs = 0.0f;
  };

  Frame FrameAt(
    const Machine& machine,
    const float share
  )
  {
    const float card = machine.fixedMs + machine.pixelMs * share * share;
    const float other = std::max(machine.cpuMs, machine.limitMs);
    const float ms = std::max(std::max(card, other), machine.displayMs);
    if (machine.displayMs > 0.0f) {
      return Frame{ms, ms - machine.cpuMs};
    }
    return Frame{ms, card > other ? card - machine.cpuMs : 0.2f};
  }

  struct Outcome
  {
    float share = 1.0f;
    float lowest = 1.0f;
    float highest = 0.0f;
    int changes = 0;
    int lateFrames = 0; // in the second half
    float frameMs = 0.0f;
  };

  Outcome PlayFrames(
    DynamicResolution& controller,
    const Machine& machine,
    const float fps,
    const int frames,
    const float ceiling = 1.0f,
    const float startShare = 1.0f
  )
  {
    DynamicResolution::Settings settings;
    settings.targetFps = fps;
    settings.ceiling = ceiling;
    Outcome outcome;
    float share = std::min(startShare, ceiling);
    for (int index = 0; index < frames; ++index) {
      const Frame frame = FrameAt(machine, share);
      const float next = controller.Frame(settings, frame.ms, frame.waitMs);
      outcome.changes += next != share ? 1 : 0;
      share = next;
      outcome.lowest = std::min(outcome.lowest, share);
      outcome.highest = std::max(outcome.highest, share);
      if (index >= frames / 2) {
        outcome.lateFrames += frame.ms > 1000.0f / fps * DynamicResolution::kLate ? 1 : 0;
      }
    }
    outcome.share = share;
    outcome.frameMs = FrameAt(machine, share).ms;
    return outcome;
  }
} // namespace

TEST(
  GalDynamicResolution,
  NoFrameRateSetGivesTheCeiling
)
{
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.ceiling = 0.75f;
  EXPECT_FLOAT_EQ(controller.Frame(settings, 40.0f, 35.0f), 0.75f);
  settings.targetFps = -5.0f;
  EXPECT_FLOAT_EQ(controller.Frame(settings, 40.0f, 35.0f), 0.75f);
}

TEST(
  GalDynamicResolution,
  ADeviceThatDoesNotMeasureGivesTheCeiling
)
{
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  for (int index = 0; index < 100; ++index) {
    EXPECT_FLOAT_EQ(controller.Frame(settings, 40.0f, -1.0f), 1.0f);
  }
}

TEST(
  GalDynamicResolution,
  AHeavyViewSettlesWhereTheFrameRateHolds
)
{
  // Full size takes 27 ms; 90 frames a second need 11.1 ms, which this card reaches near a share of 0.58.
  DynamicResolution controller;
  const Outcome outcome = PlayFrames(controller, Machine{}, 90.0f, 3000);
  EXPECT_GT(outcome.share, 0.54f);
  EXPECT_LT(outcome.share, 0.62f);
  EXPECT_LT(outcome.frameMs, 1000.0f / 90.0f * 1.05f);
  EXPECT_LT(outcome.lateFrames, 1500 / 20) << "more than one frame in twenty late once settled";
  EXPECT_LT(outcome.changes, 40) << "the share keeps moving";
}

TEST(
  GalDynamicResolution,
  ALowerFrameRateKeepsMoreOfTheView
)
{
  DynamicResolution ninety;
  DynamicResolution sixty;
  const Outcome fast = PlayFrames(ninety, Machine{}, 90.0f, 3000);
  const Outcome slow = PlayFrames(sixty, Machine{}, 60.0f, 3000);
  EXPECT_GT(slow.share, fast.share + 0.1f);
  EXPECT_LT(slow.frameMs, 1000.0f / 60.0f * 1.05f);
}

TEST(
  GalDynamicResolution,
  TheShareStaysInsideItsLimits
)
{
  // Too heavy for any share: it rests on the floor. A ceiling under what would fit: it rests on the ceiling.
  DynamicResolution heavy;
  const Outcome floor = PlayFrames(heavy, Machine{9.0f, 60.0f, 5.0f, 0.0f}, 90.0f, 2000);
  EXPECT_FLOAT_EQ(floor.share, 0.5f);
  EXPECT_FLOAT_EQ(floor.lowest, 0.5f);

  DynamicResolution light;
  const Outcome ceiling = PlayFrames(light, Machine{1.0f, 4.0f, 3.0f, 0.0f}, 90.0f, 2000, 0.67f);
  EXPECT_FLOAT_EQ(ceiling.share, 0.67f);
  EXPECT_FLOAT_EQ(ceiling.highest, 0.67f);
}

TEST(
  GalDynamicResolution,
  AFrameTheProcessorMadeLateCostsNoSharpness
)
{
  // 20 ms on the frame thread, 5 ms on the card: late, but drawing smaller would change nothing.
  DynamicResolution controller;
  const Outcome outcome = PlayFrames(controller, Machine{1.0f, 4.0f, 20.0f, 0.0f}, 90.0f, 2000);
  EXPECT_FLOAT_EQ(outcome.lowest, 1.0f);
  EXPECT_EQ(outcome.changes, 0);
}

TEST(
  GalDynamicResolution,
  OneStalledFrameChangesNothing
)
{
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  for (int index = 0; index < 200; ++index) {
    ASSERT_FLOAT_EQ(controller.Frame(settings, 9.0f, 4.0f), 1.0f);
  }
  // A load or another program: half a second, all of it waiting. Then the usual frames again.
  EXPECT_FLOAT_EQ(controller.Frame(settings, 500.0f, 495.0f), 1.0f);
  for (int index = 0; index < 200; ++index) {
    EXPECT_FLOAT_EQ(controller.Frame(settings, 9.0f, 4.0f), 1.0f);
  }
}

TEST(
  GalDynamicResolution,
  TheShareComesBackWhenTheLoadGoes
)
{
  DynamicResolution controller;
  const Outcome heavy = PlayFrames(controller, Machine{}, 90.0f, 2000);
  ASSERT_LT(heavy.share, 0.7f);
  // The battle is over: the card has time to spare at full size.
  const Outcome light = PlayFrames(controller, Machine{1.0f, 4.0f, 3.0f, 0.0f}, 90.0f, 400, 1.0f, heavy.share);
  EXPECT_FLOAT_EQ(light.share, 1.0f);
}

TEST(
  GalDynamicResolution,
  TheShareComesBackUnderAFrameLimitAtTheTarget
)
{
  // A limit pins every frame to the target's length, so the frame time shows no spare time: the larger share is tried.
  DynamicResolution controller;
  const float limit = 1000.0f / 90.0f;
  const Outcome heavy = PlayFrames(controller, Machine{3.0f, 24.0f, 5.0f, limit}, 90.0f, 2000);
  ASSERT_LT(heavy.share, 0.7f);
  const Outcome light = PlayFrames(controller, Machine{1.0f, 4.0f, 3.0f, limit}, 90.0f, 3000, 1.0f, heavy.share);
  EXPECT_FLOAT_EQ(light.share, 1.0f);
}

TEST(
  GalDynamicResolution,
  TheShareComesBackWhenTheProcessorBecomesTheLimit
)
{
  DynamicResolution controller;
  const Outcome heavy = PlayFrames(controller, Machine{}, 90.0f, 2000);
  ASSERT_LT(heavy.share, 0.7f);
  const Outcome bound = PlayFrames(controller, Machine{1.0f, 4.0f, 20.0f, 0.0f}, 90.0f, 1500, 1.0f, heavy.share);
  EXPECT_FLOAT_EQ(bound.share, 1.0f);
}

TEST(
  GalDynamicResolution,
  ATryThatDoesNotFitIsRepeatedLessOften
)
{
  // Just under the target at a share of 0.9: each larger share tried is late and taken back, and the tries thin out.
  DynamicResolution controller;
  const Machine machine{3.0f, 10.0f, 5.0f, 0.0f};
  const Outcome first = PlayFrames(controller, machine, 90.0f, 4000);
  const Outcome later = PlayFrames(controller, machine, 90.0f, 4000, 1.0f, first.share);
  EXPECT_LT(later.changes, first.changes);
  EXPECT_LE(later.changes, 12) << "more than one change in 330 frames";
  EXPECT_GT(later.lowest, 0.85f);
  EXPECT_LT(later.highest, 0.96f);
}

TEST(
  GalDynamicResolution,
  ALowerCeilingIsFollowedAtOnce
)
{
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  for (int index = 0; index < 50; ++index) {
    ASSERT_FLOAT_EQ(controller.Frame(settings, 6.0f, 0.3f), 1.0f);
  }
  settings.ceiling = 0.67f; // the player picked a smaller render resolution
  EXPECT_FLOAT_EQ(controller.Frame(settings, 6.0f, 0.3f), 0.67f);
}

TEST(
  GalDynamicResolution,
  AFrameTheDisplayPacesCostsAlmostNoSharpness
)
{
  // A 60 Hz display holds every frame at 16.7 ms and the frame thread waits on the card's fence for it, as it does
  // for a slow card; the card itself needs 7.5 ms. A smaller share shortens nothing, so it is taken back.
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  const Machine machine{1.0f, 6.5f, 5.5f, 0.0f, 16.7f};
  float share = 1.0f;
  int smaller = 0;
  for (int index = 0; index < 6000; ++index) {
    const Frame frame = FrameAt(machine, share);
    share = controller.Frame(settings, frame.ms, frame.waitMs);
    smaller += share < 1.0f ? 1 : 0;
    ASSERT_GE(share, 0.79f) << "a second smaller share on top of one that gained nothing";
  }
  EXPECT_FLOAT_EQ(share, 1.0f);
  EXPECT_LT(smaller, 6000 / 50) << "more than one frame in fifty drawn smaller for nothing";
}

TEST(
  GalDynamicResolution,
  AnotherProgramsBurstsDoNotFakeAGain
)
{
  // The same display-paced frames, and every seventh one 12 ms longer because another program used the card. A
  // burst just before a smaller share must not make that share look like a gain.
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  const Machine machine{1.0f, 6.5f, 5.5f, 0.0f, 16.7f};
  float share = 1.0f;
  int smaller = 0;
  for (int index = 0; index < 6000; ++index) {
    Frame frame = FrameAt(machine, share);
    if (index % 7 == 3) {
      frame.ms += 12.0f;
      frame.waitMs += 12.0f;
    }
    share = controller.Frame(settings, frame.ms, frame.waitMs);
    smaller += share < 1.0f ? 1 : 0;
    ASSERT_GE(share, 0.79f) << "a second smaller share on top of one that gained nothing, frame " << index;
  }
  EXPECT_LT(smaller, 6000 / 20) << "more than one frame in twenty drawn smaller for nothing";
}

TEST(
  GalDynamicResolution,
  AStallAndItsCatchUpFramesDoNotHideAGain
)
{
  // A heavy view, and every ninth frame the frame thread stalls for 25 ms and then catches up with two short frames
  // (the card had drained its queue). Those short frames are not the pace before a smaller share: it still gains.
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  const Machine machine;
  float share = 1.0f;
  float highest = 0.0f;
  double sum = 0.0;
  for (int index = 0; index < 4000; ++index) {
    Frame frame = FrameAt(machine, share);
    const int phase = index % 9;
    if (phase == 6) {
      frame.ms += 25.0f;
    } else if (phase > 6) {
      frame = Frame{machine.cpuMs, 0.2f};
    }
    share = controller.Frame(settings, frame.ms, frame.waitMs);
    if (index >= 2000) {
      highest = std::max(highest, share);
      sum += share;
    }
  }
  EXPECT_LE(highest, 0.75f) << "a smaller share that gained was taken back";
  EXPECT_LE(sum / 2000.0, 0.64);
}

TEST(
  GalDynamicResolution,
  ABusyMachinesSpreadDoesNotMoveTheShare
)
{
  // A heavy view on a busy machine: every frame a few percent off, and one in nine longer by another program's
  // work on the card. The share stays where the frame rate holds.
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  const Machine machine;
  std::uint32_t seed = 12345U;
  const auto random = [&seed]() {
    seed = seed * 1664525U + 1013904223U;
    return static_cast<float>(seed >> 8U) / 16777216.0f;
  };
  float share = 1.0f;
  float highest = 0.0f;
  double sum = 0.0;
  for (int index = 0; index < 8000; ++index) {
    Frame frame = FrameAt(machine, share);
    const float spread = 1.0f + (random() - 0.5f) * 0.08f;
    frame.ms *= spread;
    frame.waitMs *= spread;
    if (random() < 1.0f / 9.0f) {
      const float extra = 8.0f + 6.0f * random();
      frame.ms += extra;
      frame.waitMs += extra;
    }
    share = controller.Frame(settings, frame.ms, frame.waitMs);
    if (index >= 4000) {
      highest = std::max(highest, share);
      sum += share;
    }
  }
  EXPECT_LE(highest, 0.75f);
  EXPECT_LE(sum / 4000.0, 0.62);
  EXPECT_GE(sum / 4000.0, 0.5);
}

TEST(
  GalDynamicResolution,
  ACardBehindADisplayKeepsTheShareThatStillGains
)
{
  // A heavy view behind a 60 Hz display, and 90 asked for: down to where the card fits the display's 16.7 ms a
  // smaller share gains, below it nothing. The share stays near that point: not at the floor, not back at the top.
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  const Machine machine{3.0f, 24.0f, 5.0f, 0.0f, 16.7f};
  float share = 1.0f;
  float lowest = 1.0f;
  float highest = 0.0f;
  double sum = 0.0;
  for (int index = 0; index < 8000; ++index) {
    const Frame frame = FrameAt(machine, share);
    share = controller.Frame(settings, frame.ms, frame.waitMs);
    if (index >= 4000) {
      lowest = std::min(lowest, share);
      highest = std::max(highest, share);
      sum += share;
    }
  }
  EXPECT_GE(lowest, 0.55f);
  EXPECT_LE(highest, 0.95f);
  EXPECT_NEAR(sum / 4000.0, 0.76, 0.08); // the card fits 16.7 ms at 0.755
}

TEST(
  GalDynamicResolution,
  SmallStepsThatGainNothingAreTakenBack
)
{
  // The display paces the frame a little over the frame rate asked for (62 on a 60 Hz display), so a step down is
  // small. It gains nothing and is taken back.
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 62.0f;
  const Machine machine{1.0f, 6.5f, 5.5f, 0.0f, 16.7f};
  float share = 1.0f;
  double sum = 0.0;
  for (int index = 0; index < 8000; ++index) {
    const Frame frame = FrameAt(machine, share);
    share = controller.Frame(settings, frame.ms, frame.waitMs);
    ASSERT_GE(share, 0.9f) << "frame " << index;
    sum += index >= 4000 ? share : 0.0f;
  }
  EXPECT_GE(sum / 4000.0, 0.97);
}

TEST(
  GalDynamicResolution,
  ASlowCardBehindADisplaySettlesAllTheSame
)
{
  // Full size takes 27 ms and the display shows 60 frames a second: here the smaller share does shorten the frame.
  DynamicResolution controller;
  const Outcome outcome = PlayFrames(controller, Machine{3.0f, 24.0f, 5.0f, 0.0f, 16.7f}, 60.0f, 6000);
  EXPECT_LT(outcome.share, 0.8f);
  EXPECT_GT(outcome.share, 0.7f);
  EXPECT_LT(outcome.frameMs, 1000.0f / 60.0f * 1.02f);
}

TEST(
  GalDynamicResolution,
  AFrameManyTargetsLongStillReachesTheFloor
)
{
  // 69 ms at full size against an 11 ms target: each smaller share gains, though every frame is over three targets.
  DynamicResolution controller;
  const Outcome outcome = PlayFrames(controller, Machine{9.0f, 60.0f, 5.0f, 0.0f}, 90.0f, 300);
  EXPECT_FLOAT_EQ(outcome.share, 0.5f);
}

// ren_RenderScaleFps below 0, Android's default: Automatic holds the frame rate limit, a picked resolution stays.
TEST(
  GalDynamicResolution,
  AutomaticHoldsTheFrameRateLimit
)
{
  using scfa::gal::DynamicResolutionTargetFps;
  EXPECT_FLOAT_EQ(DynamicResolutionTargetFps(-1.0f, true, 60.0f), 60.0f);
  EXPECT_FLOAT_EQ(DynamicResolutionTargetFps(-1.0f, true, 0.0f), 0.0f);   // no limit: nothing to hold
  EXPECT_FLOAT_EQ(DynamicResolutionTargetFps(-1.0f, false, 60.0f), 0.0f); // the player's 67 % stays 67 %
  EXPECT_FLOAT_EQ(DynamicResolutionTargetFps(0.0f, true, 60.0f), 0.0f);   // off
  EXPECT_FLOAT_EQ(DynamicResolutionTargetFps(90.0f, true, 60.0f), 90.0f); // a frame rate of the player's own
  EXPECT_FLOAT_EQ(DynamicResolutionTargetFps(90.0f, false, 60.0f), 90.0f);
}

// A tablet: 1.5 of its 3.9 million pixels, a frame limit of 60 and a card a little too slow for that.
TEST(
  GalDynamicResolution,
  ATabletsAutomaticGivesAFewPixelsForTheLimit
)
{
  Machine tablet;
  tablet.fixedMs = 8.0f;
  tablet.pixelMs = 24.2f; // 17.3 ms at 62 %
  tablet.cpuMs = 9.0f;
  tablet.limitMs = 1000.0f / 60.0f;
  DynamicResolution controller;
  const Outcome outcome = PlayFrames(controller, tablet, 60.0f, 7200, 0.62f, 0.62f);
  EXPECT_GE(outcome.lowest, 0.5f);
  EXPECT_GT(outcome.share, 0.55f);
  EXPECT_LT(outcome.share, 0.61f);
  EXPECT_LT(outcome.lateFrames, 3600 / 20); // the tries at a larger share, one in about eight seconds
}

TEST(
  GalDynamicResolution,
  AFloorAboveTheCeilingGivesWay
)
{
  // The player's render resolution is 60 % and the floor says 75 %: the share is the player's.
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  settings.floor = 0.75f;
  settings.ceiling = 0.6f;
  for (int index = 0; index < 200; ++index) {
    ASSERT_FLOAT_EQ(controller.Frame(settings, 30.0f, 25.0f), 0.6f);
  }
}

TEST(
  GalDynamicResolution,
  ALargerFloorIsKept
)
{
  DynamicResolution controller;
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  settings.floor = 0.75f;
  float share = 1.0f;
  for (int index = 0; index < 1000; ++index) {
    const Frame frame = FrameAt(Machine{}, share);
    share = controller.Frame(settings, frame.ms, frame.waitMs);
    ASSERT_GE(share, 0.75f);
  }
  EXPECT_FLOAT_EQ(share, 0.75f);
}

// Issue #1193: a frame has one decision, and each of two displays applies it to what it may have.
TEST(
  GalDynamicResolution,
  AnotherDisplayGoesAsFarBelowItsOwnCeiling
)
{
  using scfa::gal::DynamicResolutionShareFor;
  // A 4K picture may have half of its size, one of 1080p all of it: at rest each has what it may have.
  EXPECT_FLOAT_EQ(DynamicResolutionShareFor(0.5f, 0.5f, 1.0f, 0.5f), 1.0f);
  EXPECT_FLOAT_EQ(DynamicResolutionShareFor(1.0f, 1.0f, 0.67f, 0.5f), 0.67f);
  // The first one gives up a fifth, and so does the other.
  EXPECT_FLOAT_EQ(DynamicResolutionShareFor(0.8f, 1.0f, 0.75f, 0.5f), 0.6f);
  EXPECT_FLOAT_EQ(DynamicResolutionShareFor(0.8f, 1.0f, 1.0f, 0.5f), 0.8f);
  // Neither goes below the smallest share, but for a ceiling that is lower.
  EXPECT_FLOAT_EQ(DynamicResolutionShareFor(0.5f, 1.0f, 0.75f, 0.5f), 0.5f);
  EXPECT_FLOAT_EQ(DynamicResolutionShareFor(0.5f, 1.0f, 0.4f, 0.5f), 0.4f);
}

TEST(
  GalDynamicResolution,
  ResetStartsAtTheCeilingAgain
)
{
  DynamicResolution controller;
  const Outcome heavy = PlayFrames(controller, Machine{}, 90.0f, 1000);
  ASSERT_LT(heavy.share, 0.7f);
  controller.Reset();
  DynamicResolution::Settings settings;
  settings.targetFps = 90.0f;
  EXPECT_FLOAT_EQ(controller.Frame(settings, 9.0f, 0.3f), 1.0f);
}
