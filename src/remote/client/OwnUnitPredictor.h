// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <array>
#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

#include "remote/client/BeatSynthesis.h"

// Added in our engine implementation, server mode (docs/CLIENT_SERVER.md "Own units on the client"): the player's own
// units are shown ahead of the rest of the picture, where the server will have them when an order given now takes
// effect, so a click moves them at once instead of a round trip and the view buffer later.
//
// The display shows beat `D` (the view buffer holds the newest beats, InterpBuffer.h). An order sent now goes in at a
// beat the server answers with (`CommandAnswer`); the driver measures how far past the newest view that lands, and
// the display depth plus that is the lead `K`. Each own unit is shown at beat `D + K`:
// - up to the newest real view `N`, from the server's data (exact);
// - past it, carried on from the unit's state at `N`: towards the target of an order sent and not yet in the data,
//   with the unit's blueprint speed, acceleration, brake and turn rate, else by its last beat's motion, stopping at
//   the target of its last order; along the route the server's navigator has for it, when the server sent one
//   (issue #795, wire/PathLane.h).
// What the client learns later (a view, an answer, a new order) changes where a unit should stand; the difference
// between what it showed and what it now works out for that tick becomes an offset that fades over `smoothSeconds`,
// so a correction never jumps. One over `snapDistance` is applied at once (a teleport, a transport drop).
//
// Air units, structures and units attached to something are never led: they are shown on the display's beat with
// everything else. A unit at rest shows the same at `D` and `D + K`, so leading it costs nothing.
//
// Pure logic on plain transforms, for the unit tests; the driver feeds it the packets and commands.

namespace scfa::remote::client
{
  struct SPredictConfig
  {
    bool enabled = true;           // `net_ClientPredict`
    std::int32_t maxLeadBeats = 8; // `net_ClientPredictMaxLead`: the lead is never longer
    float smoothSeconds = 0.15f;   // `net_ClientPredictSmoothMs` / 1000: how long a correction takes to fade (1/e)
    float snapDistance = 12.0f;    // a correction longer than this (world units) is applied at once
    float beatSeconds = 0.1f;      // a beat of game time
    // Issue #795: the server's route is steered along only while the data shows the unit following it (heading within
    // 45 degrees of its next corner, turning towards it, or getting going); a unit the server moves elsewhere (a
    // formation's catch-up, a crowd) is carried on by its motion instead.
    bool routeWhileFollowed = true;
    // Issue #795: while the prediction moves the unit, a drawn step points no further off the drawn facing than 10
    // degrees or the prediction's own slide; the rest is drawn once the unit has turned (a new view turned the path
    // faster than the unit turns), unless the step goes back past its side; at most a second of its full-speed travel
    // is held back.
    bool stepKeepsFacing = true;

    [[nodiscard]] bool operator==(const SPredictConfig& other) const noexcept = default;
  };

  /** How a unit moves, from its blueprint's `Physics` (speeds per second, turn rate in degrees per second). */
  struct SPredictMotion
  {
    float maxSpeed = 0.0f;
    float acceleration = 0.0f;
    float brake = 0.0f; // 0: the blueprint has no MaxBrake, and the unit brakes at `acceleration` (as the engine does)
    float turnRateDegrees = 0.0f;
    bool groundFollow = false; // stands on the terrain (land units): heights from `SetHeights`
    bool leads = false;        // may be shown ahead at all (mobile, not air, not attached)

    [[nodiscard]] bool operator==(const SPredictMotion& other) const noexcept = default;
  };

  struct SPredictStats
  {
    std::uint64_t commands = 0;           // commands sent
    std::uint64_t moveCommands = 0;       // of them, moves the client predicted
    std::uint64_t answered = 0;           // answers taken
    std::uint64_t refused = 0;            // of them, refused or dropped
    std::uint64_t answerOrderLost = 0;    // answers that came with no command waiting (counts must stay 0)
    std::uint64_t corrections = 0;        // corrections added to a unit's offset
    std::uint64_t snaps = 0;              // corrections applied at once
    std::uint64_t slidesHeld = 0;         // drawn steps held to the facing (issue #795: no sideways slide)
    double correctionSum = 0.0;           // their lengths, all told
    double correctionMost = 0.0;          // the longest
    std::uint64_t displayed = 0;          // unit transforms given to the display
    std::uint64_t ledDisplayed = 0;       // of them, shown ahead of the display beat
    std::uint64_t predictedDisplayed = 0; // of them, past the newest view (worked out, not the server's)
    std::uint64_t reactionsMeasured = 0;  // orders whose start the server's data showed (ReactionBeats)
    std::uint64_t paths = 0;              // routes taken from the server (OnServerPath)
    std::uint64_t pathsUnknown = 0;       // of them, for a unit not known yet (kept until it comes)
    std::uint64_t routesGuessed = 0;      // moves the client guessed a route round something for (RoutePlanner)
  };

  class COwnUnitPredictor
  {
  public:
    using HeightAt = std::function<float(float x, float z)>;

    void SetConfig(
      const SPredictConfig& config
    ) noexcept
    {
      mConfig = config;
    }
    [[nodiscard]] const SPredictConfig& Config() const noexcept
    {
      return mConfig;
    }
    /**
     * Issue #795: the route to guess for unit `id` from (fromX, fromZ) to an order's point (toX, toZ), round what the
     * client knows stands in the way (PredictRoute.h); empty `corners`: straight there. Without it, straight.
     */
    using RoutePlanner = std::function<void(
      std::uint32_t id,
      float fromX,
      float fromZ,
      float toX,
      float toZ,
      std::vector<std::array<float, 2>>& corners
    )>;
    void SetRoutePlanner(
      RoutePlanner planner
    )
    {
      mPlanner = std::move(planner);
    }
    /** The terrain ground-following units stand on; without it their height is carried from the data. */
    void SetHeights(
      HeightAt heights
    )
    {
      mHeights = std::move(heights);
    }

    /**
     * A real view's beat for one own unit: its transform at `beat` and how it moves. Units a view doesn't update keep
     * their last transform. Feed beats in order; `EndServerBeat` closes each one.
     */
    void
    OnServerTransform(std::int32_t beat, std::uint32_t id, const SSynthTransform& at, const SPredictMotion& motion);
    /** Every own unit of real beat `beat` given: it is the newest the client holds. */
    void EndServerBeat(std::int32_t beat);
    /** The unit is gone (dead, given away, no longer this player's). */
    void Forget(std::uint32_t id);
    /**
     * Issue #795: the route the server's navigator has for own unit `id` at real beat `beat`, as corners (world x, z),
     * the first the point it steers at; empty: none. Units carried on past the newest view follow it.
     */
    void OnServerPath(std::int32_t beat, std::uint32_t id, std::span<const std::array<float, 2>> corners);
    /** Every unit's route is gone (the server sends them all again). */
    void ForgetPaths();

    /**
     * A command frame sent to the server, in the order sent (every command, so answers pair up). `move`: the order
     * the client predicts, a move to a ground point that replaces the units' queue; its units and target.
     */
    struct SSentCommand
    {
      bool move = false;
      std::vector<std::uint32_t> ids;
      float x = 0.0f;
      float y = 0.0f;
      float z = 0.0f;
      std::int32_t expectedBeat = 0; // the beat it is likely to go in, as the driver estimates it
    };
    void OnCommandSent(SSentCommand command);
    /** The server's answer for the oldest command not yet answered: the beat it went in, or none (refused, dropped). */
    void OnCommandAnswered(std::optional<std::int32_t> beat);

    /**
     * The session shows the beat `displayBeat` at a new display tick (`advanced`), with own units `leadBeats` ahead.
     * Then `Display` for each own unit. A tick with no display time (a catch-up beat) holds every unit where it was.
     */
    void BeginDisplay(std::int32_t displayBeat, std::int32_t leadBeats, bool advanced);
    /** What to show for `id` at this tick: the session draws it from `last` to `cur`. False: not one of ours. */
    [[nodiscard]] bool Display(std::uint32_t id, SSynthTransform& last, SSynthTransform& cur);
    /** Every unit `Display` has a transform for. */
    void ForEachUnit(const std::function<void(std::uint32_t)>& visit) const;
    /** Whether the predictor knows `id` (it gets display transforms). */
    [[nodiscard]] bool Knows(
      std::uint32_t id
    ) const
    {
      return mUnits.contains(id);
    }

    /** The ground point of `id`'s newest order goal; false: none. For `net_ClientPredictTrace`. */
    [[nodiscard]] bool NewestGoal(
      const std::uint32_t id,
      float& x,
      float& z
    ) const
    {
      const auto found = mUnits.find(id);
      if (found == mUnits.end() || found->second.goals.empty()) {
        return false;
      }
      x = found->second.goals.back().x;
      z = found->second.goals.back().z;
      return true;
    }

    /** Where `id` stands at `beat` with what the client knows now (no offset); false: unknown. For the tests. */
    [[nodiscard]] bool RawAt(std::uint32_t id, std::int32_t beat, SSynthTransform& out) const;
    /**
     * Where the screen will draw `id` at `beat`: its prediction there with the correction it is shown with now. False:
     * not a unit that is led (not ours, or one `Display` leaves to the data).
     */
    [[nodiscard]] bool LeadAt(std::uint32_t id, std::int32_t beat, SSynthTransform& out) const;
    /** The lead the last display tick showed own units with, in beats past the beat displayed. */
    [[nodiscard]] std::int32_t ShownLead() const noexcept
    {
      return mDisplayBeat - mLowestDisplay;
    }

    [[nodiscard]] const SPredictStats& Stats() const noexcept
    {
      return mStats;
    }
    [[nodiscard]] std::int32_t NewestBeat() const noexcept
    {
      return mNewest;
    }
    /**
     * How many beats after a move order goes in the server's data shows the unit acting on it (the sim starts a move a
     * few beats later: a path search, the steering's turn), the median of the last orders measured.
     */
    [[nodiscard]] std::int32_t ReactionBeats() const noexcept
    {
      return mReactionBeats;
    }
    /** The beat own units are shown at this tick (the display's beat and the lead). */
    [[nodiscard]] std::int32_t LedBeat() const noexcept
    {
      return mDisplayBeat;
    }

  private:
    struct SSample
    {
      std::int32_t beat = 0;
      SSynthTransform at;
    };
    /** An order a unit follows in the prediction: where to, and from which beat. */
    struct SGoal
    {
      std::uint64_t command = 0; // its sequence number (`mSent`)
      float x = 0.0f;
      float y = 0.0f;
      float z = 0.0f;
      std::int32_t beat = 0; // the beat it goes in: the answer's, else the driver's estimate
      bool answered = false;
      bool reactionSeen = false; // its start in the data was measured (ReactionBeats)
      // One unit of a group moved together: the point is a guess at its place in the formation the sim lays out
      // around the target, so once the data shows the unit acting on the order, the data's motion leads, not the point.
      bool guessed = false;
      // Issue #795: the route the client guessed for it round what stands in the way (corners, world x, z); empty:
      // straight there.
      std::vector<std::array<float, 2>> route;
      std::array<float, 2> routeFrom{}; // where the unit stood when it was guessed
    };
    struct SUnit
    {
      SPredictMotion motion;
      std::deque<SSample> history; // the server's transforms, ascending beats
      std::vector<SGoal> goals;    // newest last
      // Issue #795: the server's route for it (corners, world x, z) and the real beat it last changed; empty: none.
      std::vector<std::array<float, 2>> path;
      std::int32_t pathBeat = -1;
      // The display: what it last showed, the raw transform that came from and the beat it stood for.
      bool shown = false;
      SSynthTransform shownAt;
      SSynthTransform rawAt;
      std::int32_t rawBeat = 0;
      // The step on the ground the last tick drew.
      float stepX = 0.0f;
      float stepZ = 0.0f;
      // The correction still to fade: position, and orientation as a quaternion (w, x, y, z).
      float ex = 0.0f;
      float ey = 0.0f;
      float ez = 0.0f;
      SSynthTransform eq; // only its orientation is used
    };
    struct SPending
    {
      std::uint64_t sequence = 0;
      bool move = false;
      std::vector<std::uint32_t> ids;
    };

    /** The server's transform of `unit` at `beat` (its latest at or before); false: none that old. */
    [[nodiscard]] static bool AuthAt(const SUnit& unit, std::int32_t beat, SSynthTransform& out);
    [[nodiscard]] bool Raw(const SUnit& unit, std::int32_t beat, SSynthTransform& out) const;
    /** Issue #795: a moving unit's drawn facing turned to its drawn step (no sideways slide while a correction fades).
     */
    void FaceDrawnStep(SUnit& unit, std::int32_t beat, const SSynthTransform& raw, SSynthTransform& shown);
    /**
     * Whether the server's data shows `unit` acting on an order that went in at `beat`: its motion at the newest view
     * differs from its motion just before that beat (it turned, braked or got going).
     */
    [[nodiscard]] bool ReactedSince(const SUnit& unit, std::int32_t beat) const;
    /**
     * The first beat after `beat` whose step in the server's data differs from the unit's step just before it (a
     * smaller change than ReactedSince asks: a unit braking gently differs a little first); `mNewest` when none.
     */
    [[nodiscard]] std::int32_t FirstChangedStep(const SUnit& unit, std::int32_t beat) const;
    /** The goal a unit follows at `beat` in the prediction, null when none. */
    [[nodiscard]] const SGoal* GoalAt(const SUnit& unit, std::int32_t beat) const;
    void Trim(SUnit& unit) const;

    SPredictConfig mConfig;
    HeightAt mHeights;
    RoutePlanner mPlanner;
    std::unordered_map<std::uint32_t, SUnit> mUnits;
    // Issue #795: routes for units not known yet (the beat and the corners), taken with their first transform.
    std::unordered_map<std::uint32_t, std::pair<std::int32_t, std::vector<std::array<float, 2>>>> mWaitingPaths;
    std::deque<SPending> mPending;       // sent and not answered, oldest first
    std::deque<std::int32_t> mReactions; // the last orders' starts in the data, beats after they went in
    std::int32_t mReactionBeats = 2;     // their median; 2 before any was measured
    std::uint64_t mSent = 0;
    std::int32_t mNewest = -1;     // the newest real beat
    std::int32_t mDisplayBeat = 0; // this tick's display beat, lead included
    std::int32_t mLowestDisplay = 0;
    bool mAdvanced = true;
    SPredictStats mStats;
  };
} // namespace scfa::remote::client
