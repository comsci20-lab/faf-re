// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (issue #779): a compact form of the reference games behind the lobby's sim-speed
// prediction (headless/SimSpeedPredict.h). For each 100 beats of a game it keeps the range of the median dispatch time
// and of the time held for 100 beats, over a fixed typical curve, and the range of units. The ratio of a player's
// curve to the typical one is largest and smallest at the ends of its straight pieces, and medians, minima and maxima
// keep the order of their inputs. So a stretch gives a proven range for any player's curve, with no use of measured
// errors. A stretch whose range leaves a question open is worked out from the original beats. The speed, the lowest
// speed, the chance and time of a slowdown and the share below +0 are therefore those of SIMSPEED_Predict; the p99
// beat and game time per real time are estimates.

#include "headless/SimSpeedPredict.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace scfa::headless
{
  /** The file's version; a file of another version isn't read. A change to what is stored or how it is made raises it.
   */
  inline constexpr std::uint32_t kSimSpeedCompactVersion = 1;
  inline constexpr std::size_t kSimSpeedCompactBeats = 100; // beats in a stretch
  inline constexpr std::size_t kSimSpeedCompactCells = 255; // ranges of units

  /** 100 beats of a reference game. Times are over the typical curve, in ms. */
  struct SSimSpeedStretch
  {
    double medianLow = 0.0; // the lowest and highest median of the last 24 beats
    double medianHigh = 0.0;
    double heldLow = 0.0; // the highest time held for 100 beats that end in the stretch: at least, and at most
    double heldHigh = 0.0;
    double mean = 0.0; // of the beats without their collections
    double heapKb = 0.0;
    std::uint8_t firstCell = 0; // the ranges of units its beats, and those its medians reach back to, lie in
    std::uint8_t lastCell = 0;
  };

  /** Some of a game's slowest beats, or of its beats with a collection. */
  struct SSimSpeedBeatGroup
  {
    std::uint32_t beats = 0;
    double ms = 0.0; // without the collection, over the typical curve
    double units = 0.0;
    double heapKb = 0.0;
  };

  struct SSimSpeedCompactGame
  {
    std::uint32_t beats = 0;
    double maxUnits = 0.0;
    double playedRatio = 0.0; // SIMSPEED_ReferenceRatio
    std::vector<SSimSpeedStretch> stretches;
    std::vector<SSimSpeedBeatGroup> slowest;
    std::vector<SSimSpeedBeatGroup> collections;
  };

  struct SSimSpeedCompact
  {
    std::uint32_t source = 0;              // SIMSPEED_SourceSum of the reference file it was made from
    std::vector<SSimSpeedReference> heads; // the games without their beats, for SIMSPEED_Pick
    std::vector<SSimSpeedCompactGame> games;
  };

  /** A checksum (CRC-32) of the reference file's text that line endings don't change. */
  [[nodiscard]] std::uint32_t SIMSPEED_SourceSum(const std::string& text);

  /** The compact file for a reference file's text; empty when the text isn't one or a game doesn't fit the format. */
  [[nodiscard]] std::string SIMSPEED_MakeCompact(const std::string& referenceText);

  /** Reads a compact file; false, and `out` untouched, for a damaged one or one of another version. */
  [[nodiscard]] bool SIMSPEED_ReadCompact(const std::string& bytes, SSimSpeedCompact& out);

  /** The original beats of the reference games: each game of the file's text is read when it is asked for. */
  class SimSpeedOriginals
  {
  public:
    explicit SimSpeedOriginals(std::string text);

    /** Throws std::runtime_error when the text doesn't hold that game. */
    [[nodiscard]] const SSimSpeedReference& Game(std::size_t index);
    [[nodiscard]] const std::string& Text() const
    {
      return mText;
    }

  private:
    std::string mText;
    std::vector<std::pair<std::size_t, std::size_t>> mSpans; // each game's part of the text
    std::vector<SSimSpeedReference> mGames;                  // no beats until asked for
  };

  /** How much of a prediction the compact form left open. */
  struct SSimSpeedCompactWork
  {
    std::size_t answers = 0;   // games times players, and the lobby's
    std::size_t refined = 0;   // answers that needed original beats
    std::size_t stretches = 0; // stretches worked out from them
  };

  /**
   * SIMSPEED_Predict from the compact form. Everything but `throughput` and `p99Ms` is what it gives. Throws what
   * SimSpeedOriginals::Game does, when a question needs the original beats.
   */
  [[nodiscard]] SSimSpeedGamePrediction SIMSPEED_PredictCompact(
    const SSimSpeedCompact& compact,
    SimSpeedOriginals& originals,
    const std::vector<const SProbeCurve*>& curves,
    const SSimSpeedGame& game,
    std::size_t referenceCount = 10,
    SSimSpeedCompactWork* work = nullptr
  );

  /**
   * The lobby's reference games: the reference file, and its compact form when that is asked for and fits it. A compact
   * file that is missing, damaged, of another version or made from another reference file is left alone, and the
   * reference file answers. The files are read by the first Count that needs them, on its thread. Any thread may ask
   * after it, but Predict only from one at a time.
   */
  class SimSpeedReferences
  {
  public:
    /** Each returns its file's bytes, or "" when there is none. */
    SimSpeedReferences(std::function<std::string()> readOriginal, std::function<std::string()> readCompact);

    /** How many reference games there are; 0 when none can be read. */
    [[nodiscard]] std::size_t Count(bool compact);
    [[nodiscard]] SSimSpeedGamePrediction Predict(
      bool compact,
      const std::vector<const SProbeCurve*>& curves,
      const SSimSpeedGame& game,
      SSimSpeedCompactWork* work = nullptr
    );
    /** The played ratios of the games most like `game`, weighted (SIMSPEED_Pick, SIMSPEED_ReferenceRatio). */
    [[nodiscard]] std::vector<SSimSpeedWeighted> PlayedRatios(bool compact, const SSimSpeedGame& game);
    /** Why the compact form isn't used, or "" while it is or wasn't asked for. */
    [[nodiscard]] std::string CompactProblem() const;

  private:
    [[nodiscard]] const std::vector<SSimSpeedReference>& Original();
    [[nodiscard]] const SSimSpeedCompact* Compact(bool wanted);

    std::function<std::string()> mReadOriginal;
    std::function<std::string()> mReadCompact;
    mutable std::mutex mLock; // the fields below; what they hold stays as it is once read
    bool mOriginalRead = false;
    bool mCompactRead = false;
    std::string mProblem;
    std::string mText; // the reference file's, read for a compact form that isn't used
    std::vector<SSimSpeedReference> mOriginal;
    SSimSpeedCompact mCompact;
    std::optional<SimSpeedOriginals> mOriginals;
  };

  /** The dispatch time a game holds for 100 beats on the slowest of these PCs, in ms: at least, and at most. */
  struct SSimSpeedHeldRange
  {
    double low = 0.0;
    double high = 0.0;
  };

  [[nodiscard]] SSimSpeedHeldRange
  SIMSPEED_HeldRange(const SSimSpeedCompactGame& game, const std::vector<const SProbeCurve*>& curves);
} // namespace scfa::headless
