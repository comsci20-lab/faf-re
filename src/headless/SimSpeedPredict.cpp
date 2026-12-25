// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "headless/SimSpeedPredict.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <deque>
#include <limits>
#include <sstream>
#include <utility>

namespace
{
  constexpr int kWindow = 24; // the dispatch times a client's median is taken over
  constexpr int kMinSpeed = -10;
  constexpr int kMaxSpeed = 50;
  constexpr int kQueueCap = 10;     // finished beats that may wait for the display
  constexpr char kFirstDigit = '$'; // the ratio's two characters per beat: base 90 from '$'
  constexpr int kDigits = 90;
  constexpr double kRatioScale = 200.0; // steps per doubling of the ratio, offset by half the range
  constexpr int kRatioOffset = kDigits * kDigits / 2;

  [[nodiscard]] double TickMs(
    const int speed
  )
  {
    return 100.0 * std::pow(10.0, -speed / 10.0);
  }

  [[nodiscard]] int SpeedOf(
    const double dispatchMs
  )
  {
    if (dispatchMs <= 0.0) {
      return kMaxSpeed;
    }
    return static_cast<int>(std::floor(10.0 * std::log10(100.0 / dispatchMs) + 1e-9));
  }

  [[nodiscard]] int GameSpeed(
    const int requested,
    const int client
  )
  {
    return std::clamp(std::min(requested, client), kMinSpeed, kMaxSpeed);
  }

  /** The last 24 dispatch times and their median, as NetSpeeds keeps them (the element at count / 2 when sorted). */
  class Ring
  {
  public:
    void Add(
      const double value
    )
    {
      mOrder.push_back(value);
      mSorted.insert(std::upper_bound(mSorted.begin(), mSorted.end(), value), value);
      if (static_cast<int>(mOrder.size()) > kWindow) {
        const double old = mOrder.front();
        mOrder.pop_front();
        mSorted.erase(std::lower_bound(mSorted.begin(), mSorted.end(), old));
      }
    }
    [[nodiscard]] bool Empty() const
    {
      return mSorted.empty();
    }
    [[nodiscard]] double Median() const
    {
      return mSorted[mSorted.size() / 2];
    }

  private:
    std::deque<double> mOrder;
    std::vector<double> mSorted;
  };

  /** Pool-adjacent-violators: the nondecreasing sequence closest to `values` in least squares. */
  [[nodiscard]] std::vector<double> Isotonic(
    const std::vector<double>& values
  )
  {
    struct SBlock
    {
      double mean;
      double weight;
      int count;
    };
    std::vector<SBlock> blocks;
    for (const double v : values) {
      blocks.push_back({v, 1.0, 1});
      while (blocks.size() > 1 && blocks[blocks.size() - 2].mean > blocks.back().mean) {
        const SBlock b = blocks.back();
        blocks.pop_back();
        SBlock& a = blocks.back();
        a.mean = (a.mean * a.weight + b.mean * b.weight) / (a.weight + b.weight);
        a.weight += b.weight;
        a.count += b.count;
      }
    }
    std::vector<double> out;
    for (const SBlock& b : blocks) {
      out.insert(out.end(), static_cast<std::size_t>(b.count), b.mean);
    }
    return out;
  }

  [[nodiscard]] std::vector<std::string> Words(
    const std::string& line
  )
  {
    std::vector<std::string> out;
    std::istringstream in(line);
    std::string word;
    while (in >> word) {
      out.push_back(word);
    }
    return out;
  }

  [[nodiscard]] bool Numbers(
    const std::string& text,
    std::vector<float>& out
  )
  {
    out.clear();
    const char* p = text.c_str();
    while (*p != '\0') {
      char* end = nullptr;
      const double v = std::strtod(p, &end);
      if (end == p) {
        return false;
      }
      out.push_back(static_cast<float>(v));
      p = end;
      if (*p == ',') {
        ++p;
      } else if (*p != '\0') {
        return false;
      }
    }
    return true;
  }

  [[nodiscard]] double Median(
    std::vector<double> values
  )
  {
    if (values.empty()) {
      return 0.0;
    }
    std::sort(values.begin(), values.end());
    const std::size_t half = values.size() / 2;
    return values.size() % 2 != 0 ? values[half] : 0.5 * (values[half - 1] + values[half]);
  }

  /** One reference's outcome for one series of dispatch times. */
  struct SOutcome
  {
    int speed = 0;
    double throughput = 0.0;
    double p99 = 0.0;
    double slowMinute = -1.0; // when the speed first stays below +0 for kSimSpeedSlowBeats beats, or -1
    int lowest = 0;           // the lowest speed held for kSimSpeedSlowBeats beats: the minimum of window maxima
    double below = 0.0;       // the share of beats below +0
    double minutes = 0.0;     // the game's length
  };

  [[nodiscard]] SOutcome Evaluate(
    const std::vector<double>& dispatch,
    const std::vector<int>& speeds,
    const scfa::headless::SSimSpeedGame& game
  )
  {
    SOutcome out;
    // The capped speeds are integers in [kMinSpeed, kMaxSpeed]: their median by counting, not sorting every beat.
    std::array<std::size_t, kMaxSpeed - kMinSpeed + 1> counts{};
    int run = 0;
    for (std::size_t t = 0; t < speeds.size(); ++t) {
      const int s = GameSpeed(game.requested, speeds[t]);
      ++counts[static_cast<std::size_t>(s - kMinSpeed)];
      run = s < 0 ? run + 1 : 0;
      if (run == scfa::headless::kSimSpeedSlowBeats && out.slowMinute < 0.0) {
        out.slowMinute = static_cast<double>(t + 1 - run) / 600.0;
      }
    }
    out.speed = game.requested;
    if (!speeds.empty()) {
      const std::size_t middle = (speeds.size() - 1) / 2; // the lower median, as the sorted list's element
      std::size_t seen = 0;
      for (std::size_t i = 0; i < counts.size(); ++i) {
        seen += counts[i];
        if (seen > middle) {
          out.speed = static_cast<int>(i) + kMinSpeed;
          break;
        }
      }
    }
    // The lowest speed the game stays at for kSimSpeedSlowBeats beats: the smallest maximum over any window of that
    // many beats, with a queue of the window's candidates for its maximum.
    const std::size_t window = static_cast<std::size_t>(scfa::headless::kSimSpeedSlowBeats);
    std::deque<std::size_t> candidates;
    std::size_t belowBeats = 0;
    out.lowest = out.speed;
    for (std::size_t t = 0; t < speeds.size(); ++t) {
      const int s = GameSpeed(game.requested, speeds[t]);
      belowBeats += s < 0 ? 1u : 0u;
      while (!candidates.empty() && GameSpeed(game.requested, speeds[candidates.back()]) <= s) {
        candidates.pop_back();
      }
      candidates.push_back(t);
      if (candidates.front() + window <= t) {
        candidates.pop_front();
      }
      if (t + 1 >= window) {
        out.lowest = std::min(out.lowest, GameSpeed(game.requested, speeds[candidates.front()]));
      }
    }
    if (!speeds.empty()) {
      out.below = static_cast<double>(belowBeats) / static_cast<double>(speeds.size());
      out.minutes = static_cast<double>(speeds.size()) / 600.0;
    }
    out.throughput = scfa::headless::SIMSPEED_Throughput(dispatch, game.requested, game.lagMs);
    out.p99 = scfa::headless::SIMSPEED_Quantile(dispatch, 0.99);
    return out;
  }

  [[nodiscard]] scfa::headless::SSimSpeedPrediction Aggregate(
    const std::vector<SOutcome>& outcomes,
    const bool beyond
  )
  {
    scfa::headless::SSimSpeedPrediction p;
    p.beyond = beyond;
    if (outcomes.empty()) {
      return p;
    }
    std::vector<double> speeds;
    std::vector<double> throughputs;
    std::vector<double> p99s;
    std::vector<double> minutes;
    std::vector<double> belows;
    std::vector<double> starts;
    p.lowest = outcomes.front().lowest;
    for (const SOutcome& o : outcomes) {
      speeds.push_back(o.speed);
      throughputs.push_back(o.throughput);
      p99s.push_back(o.p99);
      p.lowest = std::min(p.lowest, o.lowest);
      if (o.slowMinute >= 0.0) {
        minutes.push_back(o.slowMinute);
        belows.push_back(o.below);
        starts.push_back(o.minutes > 0.0 ? o.slowMinute / o.minutes : 0.0);
      }
    }
    std::sort(speeds.begin(), speeds.end());
    p.speed = static_cast<int>(speeds[(speeds.size() - 1) / 2]);
    p.throughput = Median(throughputs);
    p.p99Ms = Median(p99s);
    p.share = static_cast<double>(minutes.size()) / static_cast<double>(outcomes.size());
    if (!minutes.empty()) {
      p.fromMinute = scfa::headless::SIMSPEED_Quantile(minutes, 0.1);
      p.toMinute = scfa::headless::SIMSPEED_Quantile(minutes, 0.9);
      p.belowShare = Median(belows);
      p.slowAt = Median(starts);
    }
    return p;
  }
} // namespace

bool scfa::headless::SIMSPEED_ParseReferences(
  const std::string& text,
  std::vector<SSimSpeedReference>& out
)
{
  std::istringstream in(text);
  std::string line;
  if (!std::getline(in, line) || Words(line) != std::vector<std::string>{"scfa-simspeed-reference", "1"}) {
    return false;
  }
  std::vector<SSimSpeedReference> references;
  SSimSpeedReference* current = nullptr;
  int beats = 0;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line.empty() || line[0] == '#') {
      continue;
    }
    const std::size_t space = line.find(' ');
    const std::string key = line.substr(0, space);
    const std::string rest = space == std::string::npos ? std::string{} : line.substr(space + 1);
    if (key == "replay") {
      const std::vector<std::string> w = Words(rest);
      if (w.size() != 7) {
        return false;
      }
      SSimSpeedReference r;
      r.id = w[0];
      r.players = std::atoi(w[1].c_str());
      r.ai = w[2] == "1";
      r.mapSize = std::strtod(w[3].c_str(), nullptr);
      r.unitCap = std::atoi(w[4].c_str());
      r.loadEvery = std::max(1, std::atoi(w[5].c_str()));
      beats = std::atoi(w[6].c_str());
      if (beats <= 0) {
        return false;
      }
      references.push_back(std::move(r));
      current = &references.back();
    } else if (current == nullptr) {
      return false;
    } else if (key == "u") {
      if (!Numbers(rest, current->units)) {
        return false;
      }
    } else if (key == "h") {
      if (!Numbers(rest, current->heapKb)) {
        return false;
      }
    } else if (key == "c") {
      std::vector<float> deltas;
      if (!Numbers(rest, deltas)) {
        return false;
      }
      current->collected.assign(static_cast<std::size_t>(beats), 0u);
      long long beat = -1;
      for (const float d : deltas) {
        beat += static_cast<long long>(d);
        if (d < 1.0f || beat >= beats) {
          return false;
        }
        current->collected[static_cast<std::size_t>(beat)] = 1u;
      }
    } else if (key == "r") {
      if (rest.size() != static_cast<std::size_t>(beats) * 2u) {
        return false;
      }
      current->ratio.resize(static_cast<std::size_t>(beats));
      for (int i = 0; i < beats; ++i) {
        const int hi = rest[2 * i] - kFirstDigit;
        const int lo = rest[2 * i + 1] - kFirstDigit;
        if (hi < 0 || hi >= kDigits || lo < 0 || lo >= kDigits) {
          return false;
        }
        current->ratio[static_cast<std::size_t>(i)] =
          static_cast<float>(std::exp2((hi * kDigits + lo - kRatioOffset) / kRatioScale));
      }
    } else {
      return false;
    }
  }
  for (SSimSpeedReference& r : references) {
    if (r.ratio.empty() || r.units.empty() || r.heapKb.size() != r.units.size()) {
      return false;
    }
    if (r.collected.empty()) {
      r.collected.assign(r.ratio.size(), 0u);
    }
  }
  if (references.empty()) {
    return false;
  }
  out = std::move(references);
  return true;
}

scfa::headless::SimSpeedCurve::SimSpeedCurve(
  const SProbeCurve& curve
)
  : mGcBase(curve.gcBaseMs)
  , mGcPerByte(curve.gcMsPerByte)
{
  if (curve.steps.empty()) {
    return;
  }
  const double baseUnits = curve.steps.front().units;
  mBaseMs = curve.steps.front().meanMs;
  std::vector<std::pair<double, double>> points;
  for (std::size_t i = 1; i < curve.steps.size(); ++i) {
    // A load step at or below the baseline's units, or at the units of another, adds no point to interpolate through.
    if (curve.steps[i].units > baseUnits) {
      points.emplace_back(curve.steps[i].units, curve.steps[i].meanMs);
    }
  }
  std::sort(points.begin(), points.end());
  mXs.push_back(baseUnits);
  std::vector<double> extra;
  for (const auto& [units, ms] : points) {
    if (units > mXs.back()) {
      mXs.push_back(units);
      extra.push_back(std::max(0.0, ms - mBaseMs));
    }
  }
  mYs.push_back(0.0);
  for (const double y : Isotonic(extra)) {
    mYs.push_back(y);
  }
}

double scfa::headless::SimSpeedCurve::operator()(
  const double units
) const
{
  if (mXs.empty() || units <= mXs.front()) {
    return mBaseMs;
  }
  const std::size_t n = mXs.size();
  if (units >= mXs.back()) {
    if (n < 2) {
      return mBaseMs + mYs.back();
    }
    const double slope = (mYs[n - 1] - mYs[n - 2]) / (mXs[n - 1] - mXs[n - 2]);
    return mBaseMs + mYs.back() + slope * (units - mXs.back());
  }
  const std::size_t i = static_cast<std::size_t>(std::upper_bound(mXs.begin(), mXs.end(), units) - mXs.begin()) - 1u;
  const double t = (units - mXs[i]) / (mXs[i + 1] - mXs[i]);
  return mBaseMs + mYs[i] + t * (mYs[i + 1] - mYs[i]);
}

double scfa::headless::SimSpeedCurve::Collection(
  const double heapBytes
) const
{
  return std::max(0.0, mGcBase + mGcPerByte * heapBytes);
}

std::vector<int> scfa::headless::SIMSPEED_AdvertisedSpeeds(
  const std::vector<double>& dispatchMs
)
{
  std::vector<int> out;
  out.reserve(dispatchMs.size());
  Ring ring;
  for (const double d : dispatchMs) {
    ring.Add(d);
    out.push_back(SpeedOf(ring.Median()));
  }
  return out;
}

double scfa::headless::SIMSPEED_Throughput(
  const std::vector<double>& dispatchMs,
  const int requested,
  const double lagMs
)
{
  const std::size_t beats = dispatchMs.size();
  if (beats == 0) {
    return std::pow(10.0, requested / 10.0);
  }
  constexpr double kNever = std::numeric_limits<double>::infinity();
  std::vector<double> take(beats + 1, 0.0);
  std::vector<double> finish(beats + 1, 0.0);
  std::vector<double> issue(beats + 1, 0.0);
  Ring ring;
  double beat = TickMs(requested);
  double due = beat;
  std::size_t last = 0;
  std::size_t measured = 0;
  // Beats 1 .. n-1 finished by t: finish is nondecreasing.
  auto finishedBy = [&finish](const double t, const std::size_t n) {
    return static_cast<std::size_t>(std::upper_bound(finish.begin() + 1, finish.begin() + n, t) - finish.begin());
  };
  for (std::size_t n = 1; n <= beats; ++n) {
    while (measured < n - 1 && finish[measured + 1] <= issue[n - 1]) {
      ++measured;
      ring.Add(dispatchMs[measured - 1]);
    }
    if (!ring.Empty()) {
      beat = TickMs(GameSpeed(requested, SpeedOf(ring.Median())));
    }
    const std::size_t ahead = static_cast<std::size_t>(std::min(static_cast<int>(2000.0 / beat), 99));
    double t = issue[n - 1];
    for (;;) {
      while (last + 1 < n && take[last + 1] <= t) {
        ++last;
      }
      const double nextTake = last + 1 < n ? take[last + 1] : kNever;
      const std::size_t k = finishedBy(t, n);
      const std::size_t done = k - 1;
      if (n - last > ahead || done - last >= static_cast<std::size_t>(kQueueCap)) {
        t = nextTake;
        continue;
      }
      const double when = take[last] + static_cast<double>(n - last) * beat - lagMs;
      if (when <= t) {
        break;
      }
      const double nextFinish = k < n ? finish[k] : kNever;
      const double step = std::min({when, nextTake, nextFinish});
      t = step;
      if (step == when) {
        break;
      }
    }
    issue[n] = t;
    finish[n] = std::max(finish[n - 1], t) + dispatchMs[n - 1];
    take[n] = std::max(due, finish[n]);
    const double credit = take[n] > due ? std::min(1.0, (take[n] - due) / beat) : 0.0;
    due = take[n] + beat * (1.0 - credit);
  }
  return 100.0 * static_cast<double>(beats) / take[beats];
}

double scfa::headless::SIMSPEED_Quantile(
  std::vector<double> values,
  const double q
)
{
  if (values.empty()) {
    return std::numeric_limits<double>::quiet_NaN();
  }
  const double pos = q * static_cast<double>(values.size() - 1);
  const std::size_t lo = static_cast<std::size_t>(std::floor(pos));
  // The two order statistics around pos, without sorting all of them.
  std::nth_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(lo), values.end());
  const double low = values[lo];
  const double high = lo + 1 < values.size()
    ? *std::min_element(values.begin() + static_cast<std::ptrdiff_t>(lo) + 1, values.end())
    : low;
  return low + (high - low) * (pos - static_cast<double>(lo));
}

std::vector<double> scfa::headless::SIMSPEED_PredictBeats(
  const SSimSpeedReference& reference,
  const SimSpeedCurve& curve
)
{
  std::vector<double> out;
  out.reserve(reference.ratio.size());
  const std::size_t samples = reference.units.size();
  for (std::size_t t = 0; t < reference.ratio.size(); ++t) {
    const std::size_t j = std::min(t / static_cast<std::size_t>(reference.loadEvery), samples - 1);
    double ms = reference.ratio[t] * curve(reference.units[j]);
    if (reference.collected[t] != 0u) {
      ms += curve.Collection(static_cast<double>(reference.heapKb[j]) * 1024.0);
    }
    out.push_back(ms);
  }
  return out;
}

std::vector<std::size_t> scfa::headless::SIMSPEED_Pick(
  const std::vector<SSimSpeedReference>& references,
  const SSimSpeedGame& game,
  const std::size_t count
)
{
  std::vector<std::pair<double, std::size_t>> ranked;
  for (std::size_t i = 0; i < references.size(); ++i) {
    const SSimSpeedReference& r = references[i];
    const double size = game.mapSize > 0.0 && r.mapSize > 0.0 ? std::fabs(std::log2(game.mapSize / r.mapSize)) : 1.0;
    const double distance = size + 0.25 * std::abs(game.players - r.players) + (game.ai != r.ai ? 1.0 : 0.0);
    ranked.emplace_back(distance, i);
  }
  std::stable_sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) {
    return a.first < b.first;
  });
  std::vector<std::size_t> out;
  for (std::size_t i = 0; i < ranked.size() && out.size() < count; ++i) {
    out.push_back(ranked[i].second);
  }
  return out;
}

scfa::headless::SSimSpeedGamePrediction scfa::headless::SIMSPEED_Predict(
  const std::vector<SSimSpeedReference>& references,
  const std::vector<const SProbeCurve*>& curves,
  const SSimSpeedGame& game,
  const std::size_t referenceCount
)
{
  SSimSpeedGamePrediction out;
  out.players.resize(curves.size());
  const std::vector<std::size_t> picked = SIMSPEED_Pick(references, game, referenceCount);
  out.references = picked.size();
  std::vector<SimSpeedCurve> fitted;
  std::vector<std::size_t> owners; // the curve index of each fitted curve
  for (std::size_t i = 0; i < curves.size(); ++i) {
    if (curves[i] != nullptr && curves[i]->steps.size() >= 2) {
      fitted.emplace_back(*curves[i]);
      owners.push_back(i);
    }
  }
  std::vector<std::vector<SOutcome>> perPlayer(fitted.size());
  std::vector<bool> beyond(fitted.size(), false);
  std::vector<SOutcome> perGame;
  bool gameBeyond = false;
  for (const std::size_t r : picked) {
    const SSimSpeedReference& reference = references[r];
    const float maxUnits = *std::max_element(reference.units.begin(), reference.units.end());
    std::vector<double> slowest(reference.ratio.size(), 0.0);
    std::vector<int> lowest(reference.ratio.size(), kMaxSpeed);
    for (std::size_t m = 0; m < fitted.size(); ++m) {
      const std::vector<double> beats = SIMSPEED_PredictBeats(reference, fitted[m]);
      const std::vector<int> speeds = SIMSPEED_AdvertisedSpeeds(beats);
      perPlayer[m].push_back(Evaluate(beats, speeds, game));
      if (maxUnits > fitted[m].LastMeasured()) {
        beyond[m] = true;
        gameBeyond = true;
      }
      for (std::size_t t = 0; t < beats.size(); ++t) {
        slowest[t] = std::max(slowest[t], beats[t]);
        lowest[t] = std::min(lowest[t], speeds[t]);
      }
    }
    if (!fitted.empty()) {
      // Every peer waits for every client's commands, and the game runs at the lowest advertised speed: the game's
      // beat is its slowest player's, its speed the lowest one.
      perGame.push_back(Evaluate(slowest, lowest, game));
    }
  }
  for (std::size_t m = 0; m < fitted.size(); ++m) {
    out.players[owners[m]] = Aggregate(perPlayer[m], beyond[m]);
  }
  out.game = Aggregate(perGame, gameBeyond);
  return out;
}

double scfa::headless::SIMSPEED_PlayedRatio(
  const std::vector<SSimSpeedPlayedBeat>& beats,
  const SimSpeedCurve& curve
)
{
  std::vector<double> ratios;
  for (const SSimSpeedPlayedBeat& beat : beats) {
    if (!beat.collected && beat.units >= kSimSpeedPlayedMinUnits) {
      const double expected = curve(beat.units);
      if (expected > 0.0) {
        ratios.push_back(beat.dispatchMs / expected);
      }
    }
  }
  return ratios.size() >= kSimSpeedPlayedMinBeats ? Median(std::move(ratios)) : 0.0;
}

double scfa::headless::SIMSPEED_ReferenceRatio(
  const SSimSpeedReference& reference
)
{
  std::vector<double> ratios;
  const std::size_t samples = reference.units.size();
  for (std::size_t t = 0; t < reference.ratio.size(); ++t) {
    const std::size_t j = std::min(t / static_cast<std::size_t>(reference.loadEvery), samples - 1);
    if (reference.collected[t] == 0u && reference.units[j] >= kSimSpeedPlayedMinUnits) {
      ratios.push_back(reference.ratio[t]);
    }
  }
  return ratios.empty() ? 0.0 : Median(std::move(ratios));
}

scfa::headless::SSimSpeedCorrection scfa::headless::SIMSPEED_AddPlayedGame(
  SSimSpeedCorrection correction,
  const double sample
)
{
  if (!(sample > 0.0) || !std::isfinite(sample)) {
    return correction;
  }
  const double weight = std::max(0.25, 1.0 / static_cast<double>(correction.count + 1));
  const double logFactor = (1.0 - weight) * std::log(correction.factor) + weight * std::log(sample);
  correction.factor = std::clamp(std::exp(logFactor), 0.5, 2.0);
  ++correction.count;
  return correction;
}

bool scfa::headless::SIMSPEED_CorrectionDrifted(
  const SSimSpeedCorrection& correction
)
{
  return correction.count >= 3 && (correction.factor <= 0.5 || correction.factor >= 2.0);
}

std::uint32_t scfa::headless::SIMSPEED_PermilleAtHeaviestStep(
  const SProbeCurve& curve
)
{
  if (curve.steps.empty()) {
    return 0u;
  }
  const SimSpeedCurve beat(curve);
  const double ms = beat(beat.LastMeasured());
  constexpr double kBeatMs = 100.0;
  return ms > 0.0 ? static_cast<std::uint32_t>(std::clamp(1000.0 * kBeatMs / ms, 1.0, 100000.0)) : 0u;
}

scfa::headless::SProbeCurve scfa::headless::SIMSPEED_Corrected(
  SProbeCurve curve,
  const SSimSpeedCorrection& correction
)
{
  for (SProbeCurveStep& step : curve.steps) {
    step.meanMs *= correction.factor;
    step.medianMs *= correction.factor;
    step.p99Ms *= correction.factor;
  }
  return curve;
}
