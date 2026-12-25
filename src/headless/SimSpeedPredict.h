// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (issue #779): the lobby's sim-speed prediction. A reference replay was played
// once on a reference PC with a load trace; for each of its beats the reference file keeps the regular part of the
// dispatch time over the reference PC's probe curve at that beat's units, the collection beats, and the units and Lua
// heap every few beats (tools/simspeed/mkref.py writes it). A player's probe curve turns that back into the player's
// dispatch times (section 7.2), and the engine's own rules give the speed it advertises (the median of the last 24
// dispatch times), the game's speed (the lowest of the players'), game time per real time under the network pacing,
// and the p99 beat. Across the reference replays most like the game in the lobby, the share in which the speed falls
// below +0 and when. tools/simspeed/simspeed.py is the same model in Python; the tests pin the two together.

#include "headless/SimProbe.h"

#include <cstdint>
#include <string>
#include <vector>

namespace scfa::headless
{
  /** One reference replay. */
  struct SSimSpeedReference
  {
    std::string id;
    int players = 0;      // armies, AI included
    bool ai = false;      // an AI army plays
    double mapSize = 0.0; // the map's width in game units (256 = 5 km)
    int unitCap = 0;
    std::vector<float> ratio;            // per dispatched beat: regular part / the reference PC's curve at its units
    std::vector<std::uint8_t> collected; // per dispatched beat: 1 when it ran a Lua collection
    int loadEvery = 10;                  // beats between two load samples
    std::vector<float> units;            // per load sample
    std::vector<float> heapKb;           // per load sample: the Lua heap, in KB
  };

  /** Reads the reference file's text; false when it isn't one. */
  [[nodiscard]] bool SIMSPEED_ParseReferences(const std::string& text, std::vector<SSimSpeedReference>& out);

  /**
   * D_m(U) of a probe curve (issue #779, 6.2): the baseline step's time at its units, then piecewise linear through the
   * load steps after a nondecreasing fit, the last segment continued. tools/simspeed Curve.
   */
  class SimSpeedCurve
  {
  public:
    explicit SimSpeedCurve(const SProbeCurve& curve);

    [[nodiscard]] double operator()(double units) const;
    /** G_m(H): a collection's time at a Lua heap of `heapBytes`. */
    [[nodiscard]] double Collection(double heapBytes) const;
    [[nodiscard]] double LastMeasured() const
    {
      return mXs.empty() ? 0.0 : mXs.back();
    }

  private:
    double mBaseMs = 0.0;
    std::vector<double> mXs; // the baseline step's units, then each load step's
    std::vector<double> mYs; // time above the baseline at mXs: 0, then the nondecreasing fit
    double mGcBase = 0.0;
    double mGcPerByte = 0.0;
  };

  /** The speed a client advertises after each beat: floor(10 log10(100 / median of the last 24)). simspeed.py. */
  [[nodiscard]] std::vector<int> SIMSPEED_AdvertisedSpeeds(const std::vector<double>& dispatchMs);

  /**
   * Game time per real time for a client whose beats take `dispatchMs`, from the network pacing rules (issue #779,
   * 4.4) run beat by beat, the beat length following the advertised speed, capped at `requested`. simspeed.throughput
   * with follow_speed.
   */
  [[nodiscard]] double SIMSPEED_Throughput(const std::vector<double>& dispatchMs, int requested, double lagMs);

  /** The q-quantile with linear interpolation between order statistics. */
  [[nodiscard]] double SIMSPEED_Quantile(std::vector<double> values, double q);

  /** A PC's (or the whole game's) predicted dispatch time on each beat of a reference replay (issue #779, 7.2). */
  [[nodiscard]] std::vector<double>
  SIMSPEED_PredictBeats(const SSimSpeedReference& reference, const SimSpeedCurve& curve);

  /** The game in the lobby. */
  struct SSimSpeedGame
  {
    int players = 0; // armies, AI included
    bool ai = false;
    double mapSize = 0.0; // game units
    int requested = 0;    // the requested speed: 0 for a normal game
    double lagMs = 500.0; // net_Lag
  };

  /** The reference replays most like `game`, nearest first, at most `count`. */
  [[nodiscard]] std::vector<std::size_t>
  SIMSPEED_Pick(const std::vector<SSimSpeedReference>& references, const SSimSpeedGame& game, std::size_t count);

  /** What the lobby shows for one player, or for the game as a whole. */
  struct SSimSpeedPrediction
  {
    int speed = 0;            // the speed the game settles on: the median over the game of the advertised speed
    double throughput = 0.0;  // game time per real time, median over the references
    double p99Ms = 0.0;       // the p99 dispatch time, median over the references
    double share = 0.0;       // the share of references in which the speed stays below +0 for 10 game seconds
    double fromMinute = -1.0; // the earliest and latest minute at which that starts, or -1
    double toMinute = -1.0;
    int lowest = 0;          // the lowest speed any reference stays at for kSimSpeedSlowBeats beats
    double belowShare = 0.0; // in the references that slow down: the share of the game below +0, median
    double slowAt = -1.0;    // in those: when the slowdown starts, as a share of the game's length, median; or -1
    bool beyond = false;     // some reference needs more units than the probe measured
  };

  struct SSimSpeedGamePrediction
  {
    std::vector<SSimSpeedPrediction> players; // in the order of the curves; a null curve gets a default entry
    SSimSpeedPrediction game;                 // the game's speed: the lowest player's on every beat
    std::size_t references = 0;
  };

  /** The lobby's prediction: `curves` holds one curve per player, null where a player has none. */
  [[nodiscard]] SSimSpeedGamePrediction SIMSPEED_Predict(
    const std::vector<SSimSpeedReference>& references,
    const std::vector<const SProbeCurve*>& curves,
    const SSimSpeedGame& game,
    std::size_t referenceCount = 10
  );

  /** Beats the speed has to stay below +0 for a reference to count as one that slows down: 10 game seconds. */
  inline constexpr int kSimSpeedSlowBeats = 100;

  /** One dispatched beat of a played game: its time, its units (the last load sample's) and whether it collected. */
  struct SSimSpeedPlayedBeat
  {
    double dispatchMs = 0.0;
    double units = 0.0;
    bool collected = false;
  };

  /** Regular beats with fewer units than this say little about a PC: the game's own overhead fills them. */
  inline constexpr double kSimSpeedPlayedMinUnits = 100.0;
  /** A played game needs this many such beats (about 8 game minutes) to refine the curve. */
  inline constexpr std::size_t kSimSpeedPlayedMinBeats = 5000;

  /**
   * How a played game compares with the probe (issue #779, 9.1, refinement): the median, over its regular beats with
   * kSimSpeedPlayedMinUnits or more, of the dispatch time over the curve at the beat's units; 0 with too few beats.
   */
  [[nodiscard]] double SIMSPEED_PlayedRatio(const std::vector<SSimSpeedPlayedBeat>& beats, const SimSpeedCurve& curve);

  /** The same for a reference game, on its stored ratios: what a game like it gives on the probe's terms. */
  [[nodiscard]] double SIMSPEED_ReferenceRatio(const SSimSpeedReference& reference);

  /**
   * A PC's correction from played games: `count` games so far and the factor, a geometric mean that gives each new
   * game the weight 1 / (count + 1), at least 1/4, kept within 1/2 to 2.
   */
  struct SSimSpeedCorrection
  {
    int count = 0;
    double factor = 1.0;
  };

  [[nodiscard]] SSimSpeedCorrection SIMSPEED_AddPlayedGame(SSimSpeedCorrection correction, double sample);

  /**
   * Whether played games say the probe no longer describes this PC: 3 games or more with the factor at its limit, 1/2
   * or 2. A steady offset inside the limits is what the factor is for; measuring again would only reset it.
   */
  [[nodiscard]] bool SIMSPEED_CorrectionDrifted(const SSimSpeedCorrection& correction);

  /**
   * Added in our engine implementation (issue #722): the game time a PC simulates per real time at the heaviest step
   * its probe measured, 1000 = real time; 0 for a curve without steps.
   */
  [[nodiscard]] std::uint32_t SIMSPEED_PermilleAtHeaviestStep(const SProbeCurve& curve);

  /** The curve as the lobby uses it: its regular beats times the correction's factor. */
  [[nodiscard]] SProbeCurve SIMSPEED_Corrected(SProbeCurve curve, const SSimSpeedCorrection& correction);
} // namespace scfa::headless
