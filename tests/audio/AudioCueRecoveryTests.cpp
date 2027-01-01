// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// RecoverableCue (src/moho/audio/RecoverableCue.h): the cue AudioEngine::Play hands out on Windows, which
// outlives a rebuild of the XACT engine on a new sound output. Fake XACT cues and a fake sound
// bank stand in for XACT.
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <map>
#include <semaphore>
#include <set>
#include <thread>
#include <vector>

#include "moho/audio/AudioOutputWatch.h"
#include "moho/audio/CSndParams.h"
#include "moho/audio/RecoverableCue.h"

namespace
{
  using moho::RecoverableCue;

  struct CueLog
  {
    int plays = 0;
    int stops = 0;
    int destroys = 0;
    std::map<std::uint16_t, float> variables;
  };

  class FakeCue final : public moho::IXACTCue
  {
  public:
    FakeCue(
      CueLog& log,
      const std::int32_t state
    )
      : mLog(log)
      , mState(state)
    {}

    std::int32_t __stdcall Play() override
    {
      ++mLog.plays;
      mState = RecoverableCue::kPlaying;
      return 0;
    }
    void __stdcall Stop(
      std::int32_t
    ) override
    {
      ++mLog.stops;
      mState = RecoverableCue::kStopped;
    }
    std::int32_t __stdcall GetState(
      std::int32_t* const outState
    ) override
    {
      *outState = mState;
      return 0;
    }
    std::int32_t __stdcall Destroy() override
    {
      ++mLog.destroys;
      delete this;
      return 0;
    }
    void __stdcall Reserved10() override {}
    void __stdcall Reserved14() override {}
    void __stdcall Reserved18() override {}
    void __stdcall Reserved1C() override {}
    std::int32_t __stdcall SetMatrixCoefficients(
      std::uint32_t,
      std::uint32_t,
      const float*
    ) override
    {
      return 0;
    }
    std::uint16_t __stdcall GetVariableIndex(
      const char*
    ) override
    {
      return 7u;
    }
    std::int32_t __stdcall SetVariable(
      const std::uint16_t index,
      const float value
    ) override
    {
      mLog.variables[index] = value;
      return 0;
    }

    CueLog& mLog;
    std::int32_t mState;
  };

  /**
   * Prepares FakeCues; `refuse` makes Prepare fail, as XACT does while a streaming wave bank is
   * still being prepared.
   */
  class FakeBank final : public moho::IXACTSoundBank
  {
  public:
    std::uint16_t __stdcall GetCueIndex(
      const char*
    ) override
    {
      return 0u;
    }
    std::int32_t __stdcall Reserved04() override
    {
      return 0;
    }
    std::int32_t __stdcall Reserved08() override
    {
      return 0;
    }
    std::int32_t __stdcall Prepare(
      const std::uint16_t cueIndex,
      std::uint32_t,
      std::uint32_t,
      moho::IXACTCue** const outCue
    ) override
    {
      prepared.push_back(cueIndex);
      if (refuse) {
        *outCue = nullptr;
        return static_cast<std::int32_t>(0x8AC70016u); // the wave bank is not prepared
      }
      *outCue = new FakeCue(log, RecoverableCue::kPrepared);
      return 0;
    }
    std::int32_t __stdcall Play(
      std::uint16_t,
      std::uint32_t,
      std::uint32_t,
      moho::IXACTCue**
    ) override
    {
      return -1;
    }
    std::int32_t __stdcall Reserved14() override
    {
      return 0;
    }
    void __stdcall Destroy() override {}

    bool refuse = false;
    std::vector<std::uint16_t> prepared;
    CueLog log;
  };

  std::int32_t StateOf(
    moho::IXACTCue* const cue
  )
  {
    std::int32_t state = 0;
    EXPECT_EQ(cue->GetState(&state), 0);
    return state;
  }
} // namespace

TEST(
  AudioCueRecovery,
  DetachedNativeCueOutlivesWrapperWithoutCallingDriverOnDetach
)
{
  std::set<RecoverableCue*> registry;
  CueLog log;
  auto* cue = new RecoverableCue(registry, nullptr, new FakeCue(log, RecoverableCue::kStopped), 0u, 1u, true);
  auto* native = cue->TakeForRebuild();
  ASSERT_NE(native, nullptr);
  EXPECT_EQ(StateOf(cue), RecoverableCue::kPlaying);
  cue->Stop(0);
  EXPECT_EQ(StateOf(cue), RecoverableCue::kStopped);
  (void)cue->Destroy();
  EXPECT_TRUE(registry.empty());
  EXPECT_EQ(log.stops, 0);
  EXPECT_EQ(log.destroys, 0);
  EXPECT_TRUE(RecoverableCue::DestroyNative(native));
  EXPECT_EQ(log.destroys, 1);
}

#if SCFA_PLATFORM_WINDOWS
TEST(
  AudioOutputRecovery,
  RecognizesEitherPlaybackRole
)
{
  EXPECT_TRUE(moho::IsWatchedOutput(L"headset", L"speakers", L"headset"));
  EXPECT_TRUE(moho::IsWatchedOutput(L"speakers", L"speakers", L"headset"));
  EXPECT_FALSE(moho::IsWatchedOutput(L"mic", L"speakers", L"headset"));
  EXPECT_FALSE(moho::IsWatchedOutput(L"", L"", L""));
}

TEST(
  AudioOutputRecovery,
  FramesContinueWhileDriverStallsAndReconnectReplacesStaleOutput
)
{
  using namespace std::chrono_literals;
  // No global configuration: the real wrapper and impl are created without opening XACT.
  ASSERT_FALSE(moho::sSoundConfiguration);
  moho::SoundConfiguration config;
  auto engine = std::make_shared<moho::AudioEngine>("");
  config.mEngines.push_back(engine);
  auto* original = engine->mImpl;
  ASSERT_NE(original, nullptr);
  moho::AudioOutputRebuilder recovery;
  static std::binary_semaphore started{0}, resume{0};
  static std::atomic<int> calls;
  static std::atomic<bool> timedOut;
  calls = 0;
  timedOut = false;
  const auto rebuild = [](moho::AudioEngineImpl&, moho::SoundConfiguration&, bool) {
    if (++calls == 1) {
      started.release();
      timedOut = !resume.try_acquire_for(5s);
    }
    return true;
  };

  recovery.Update(config, 0, 1, false, rebuild);
  EXPECT_EQ(engine->mImpl, nullptr);
  moho::AudioEngine::Calculate3D(nullptr, engine.get(), nullptr);
  EXPECT_FALSE(engine->IsStopped(nullptr));
  moho::IXACTCue* missing = nullptr;
  EXPECT_LT(moho::AudioEngine::Play(0, &missing, engine.get(), 0, 0), 0);
  EXPECT_EQ(missing, nullptr);
  moho::sSoundConfiguration = std::make_unique<moho::SoundConfiguration>();
  moho::sSoundConfiguration->mEngines.push_back(engine);
  moho::CSndParams sound("test", "loop", nullptr, nullptr, engine);
  const auto unresolved = sound.mResolvePolicy;
  std::shared_ptr<moho::AudioEngine> resolved;
  sound.GetEngine(&resolved);
  EXPECT_FALSE(resolved);
  EXPECT_EQ(sound.mResolvePolicy, unresolved);
  moho::sSoundConfiguration.reset();
  recovery.Update(config, 250, 2, false, rebuild);
  recovery.Update(config, 500, 2, false, rebuild);
  EXPECT_EQ(calls.load(), 0);
  recovery.Update(config, 550, 2, false, rebuild);
  ASSERT_TRUE(started.try_acquire_for(5s));
  for (std::uint64_t frame = 0; frame < 120; ++frame) {
    recovery.Update(config, 600 + frame * 16, 3, false, rebuild);
    EXPECT_EQ(engine->mImpl, nullptr);
  }
  EXPECT_EQ(calls.load(), 1);
  resume.release();
  const auto deadline = std::chrono::steady_clock::now() + 5s;
  while (!engine->mImpl && std::chrono::steady_clock::now() < deadline) {
    recovery.Update(config, 3000, 3, false, rebuild);
    std::this_thread::yield();
  }
  EXPECT_FALSE(timedOut.load());
  EXPECT_EQ(calls.load(), 2);
  EXPECT_EQ(engine->mImpl, original);
}

TEST(
  AudioOutputRecovery,
  MissingOutputRetriesWithoutReattachingFailedEngine
)
{
  using namespace std::chrono_literals;
  ASSERT_FALSE(moho::sSoundConfiguration);
  moho::SoundConfiguration config;
  auto engine = std::make_shared<moho::AudioEngine>("");
  config.mEngines.push_back(engine);
  moho::AudioOutputRebuilder recovery;
  static std::atomic<int> calls;
  calls = 0;
  const auto rebuild = [](moho::AudioEngineImpl&, moho::SoundConfiguration&, bool) {
    return ++calls == 2;
  };
  recovery.Update(config, 0, 0, true, rebuild);
  EXPECT_FALSE(engine->mImpl);
  auto deadline = std::chrono::steady_clock::now() + 5s;
  std::uint64_t now = 300;
  while (recovery.Pending() && std::chrono::steady_clock::now() < deadline) {
    recovery.Update(config, now++, 0, false, rebuild);
    if (calls.load() == 1) {
      EXPECT_FALSE(engine->mImpl);
    }
    std::this_thread::yield();
  }
  EXPECT_GE(now, 2300u);
  EXPECT_EQ(calls.load(), 2);
  EXPECT_TRUE(engine->mImpl);
}
#endif

TEST(
  AudioCueRecovery,
  PlayingCueComesBackPlayingWithItsVariables
)
{
  std::set<RecoverableCue*> registry;
  CueLog oldLog;
  auto* const cue = new RecoverableCue(registry, nullptr, new FakeCue(oldLog, RecoverableCue::kPlaying), 3u, 42u, true);
  EXPECT_EQ(registry.size(), 1u);
  const std::uint16_t index = cue->GetVariableIndex("Distance");
  EXPECT_EQ(cue->SetVariable(index, 0.5f), 0);

  cue->Detach();
  EXPECT_EQ(oldLog.destroys, 1);
  EXPECT_FALSE(cue->HasCue());
  // Without its XACT cue it still reads as playing, so the game neither reaps nor replays it.
  EXPECT_EQ(StateOf(cue), RecoverableCue::kPlaying);
  EXPECT_EQ(cue->GetVariableIndex("Distance"), index);

  FakeBank bank;
  EXPECT_TRUE(cue->Restore(&bank));
  EXPECT_TRUE(cue->HasCue());
  ASSERT_EQ(bank.prepared.size(), 1u);
  EXPECT_EQ(bank.prepared[0], 42u);
  EXPECT_EQ(bank.log.plays, 1);
  EXPECT_FLOAT_EQ(bank.log.variables[index], 0.5f);

  EXPECT_EQ(cue->Destroy(), 0);
  EXPECT_EQ(bank.log.destroys, 1);
  EXPECT_TRUE(registry.empty());
}

TEST(
  AudioCueRecovery,
  PreparedCueComesBackPreparedAndPlaysLater
)
{
  std::set<RecoverableCue*> registry;
  CueLog oldLog;
  auto* const cue =
    new RecoverableCue(registry, nullptr, new FakeCue(oldLog, RecoverableCue::kPrepared), 0u, 1u, false);
  cue->Detach();
  EXPECT_EQ(StateOf(cue), RecoverableCue::kPrepared);

  FakeBank bank;
  EXPECT_TRUE(cue->Restore(&bank));
  EXPECT_EQ(bank.log.plays, 0);
  EXPECT_EQ(cue->Play(), 0);
  EXPECT_EQ(bank.log.plays, 1);
  (void)cue->Destroy();
}

TEST(
  AudioCueRecovery,
  StoppedCueStaysStopped
)
{
  std::set<RecoverableCue*> registry;
  CueLog oldLog;
  auto* const cue = new RecoverableCue(registry, nullptr, new FakeCue(oldLog, RecoverableCue::kPlaying), 0u, 1u, true);
  cue->Stop(0);
  EXPECT_EQ(oldLog.stops, 1);
  cue->Detach();

  FakeBank bank;
  EXPECT_TRUE(cue->Restore(&bank));
  EXPECT_TRUE(bank.prepared.empty());
  EXPECT_EQ(StateOf(cue), RecoverableCue::kStopped);
  (void)cue->Destroy();
}

TEST(
  AudioCueRecovery,
  CueThatEndedBeforeTheRebuildIsNotPlayedAgain
)
{
  std::set<RecoverableCue*> registry;
  CueLog oldLog;
  auto* const fake = new FakeCue(oldLog, RecoverableCue::kPlaying);
  auto* const cue = new RecoverableCue(registry, nullptr, fake, 0u, 1u, true);
  fake->mState = RecoverableCue::kStopped; // a one-shot sound that finished on its own
  cue->Detach();

  FakeBank bank;
  EXPECT_TRUE(cue->Restore(&bank));
  EXPECT_TRUE(bank.prepared.empty());
  EXPECT_EQ(StateOf(cue), RecoverableCue::kStopped);
  (void)cue->Destroy();
}

TEST(
  AudioCueRecovery,
  RestoreWaitsForTheBankThenGivesUp
)
{
  std::set<RecoverableCue*> registry;
  CueLog oldLog;
  auto* const cue = new RecoverableCue(registry, nullptr, new FakeCue(oldLog, RecoverableCue::kPlaying), 0u, 1u, true);
  cue->Detach();

  EXPECT_FALSE(cue->Restore(nullptr)); // no sound bank yet
  FakeBank bank;
  bank.refuse = true;
  EXPECT_FALSE(cue->Restore(&bank)); // its streaming wave bank is still being prepared
  EXPECT_EQ(StateOf(cue), RecoverableCue::kPlaying);

  cue->Abandon();
  EXPECT_EQ(StateOf(cue), RecoverableCue::kStopped);
  bank.refuse = false;
  EXPECT_TRUE(cue->Restore(&bank));
  EXPECT_EQ(bank.prepared.size(), 1u); // only the refused try
  (void)cue->Destroy();
}

TEST(
  AudioCueRecovery,
  CueOutlivesItsEngine
)
{
  auto* const registry = new std::set<RecoverableCue*>();
  CueLog oldLog;
  auto* const cue = new RecoverableCue(*registry, nullptr, new FakeCue(oldLog, RecoverableCue::kPlaying), 0u, 1u, true);
  cue->Detach(true); // the engine is destroyed while the game still holds the cue
  delete registry;
  EXPECT_EQ(oldLog.destroys, 1);
  EXPECT_EQ(StateOf(cue), RecoverableCue::kStopped);
  EXPECT_EQ(cue->Play(), 0);
  EXPECT_EQ(StateOf(cue), RecoverableCue::kStopped);
  EXPECT_EQ(cue->Destroy(), 0); // no registry left to leave
}
