// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include <Windows.h>
#include <objbase.h>
#include <chrono>
#include <string_view>
#include <thread>

#include "LuaTestSupport.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/misc/OfflineTranslation.h"
#include "moho/ui/KokoroVoice.h"

TEST(
  OfflineTranslation,
  DropsStaleMessagesBeforeDispatchAndKeepsFreshMessagesInOrder
)
{
  moho::OfflineTranslationQueue queue;
  ASSERT_NE(queue.Push("expired", 100), 0u);
  const auto first = queue.Push("first", 101);
  const auto second = queue.Push("second", 102);
  const auto request = queue.Pop(35100);
  ASSERT_TRUE(request);
  EXPECT_EQ(request->id, first);
  EXPECT_EQ(request->text, "first");
  const auto next = queue.Pop(35101);
  ASSERT_TRUE(next);
  EXPECT_EQ(next->id, second);
  EXPECT_TRUE(queue.Empty());
}

TEST(
  OfflineTranslation,
  ExpiredBacklogCannotBlockNewMessages
)
{
  moho::OfflineTranslationQueue queue;
  for (int i = 0; i < 32; ++i) {
    ASSERT_NE(queue.Push("waiting", 500), 0u);
  }
  EXPECT_EQ(queue.Push("still full", 35499), 0u);
  const auto fresh = queue.Push("fresh", 35500);
  ASSERT_NE(fresh, 0u);
  EXPECT_FALSE(queue.Pop(70500));
  EXPECT_TRUE(queue.Empty());
}

namespace
{
  class ChatSpeech : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      for (auto* set : {&moho::SCR_SimLuaInitSet(), &moho::SCR_CoreLuaInitSet(), &moho::SCR_UserLuaInitSet()}) {
        for (auto* form = set->mForms; form; form = form->mNextInSet) {
          if (!form->mName) {
            continue;
          }
          const std::string_view name = form->mName;
          if (
            name == "MicrochipSpeak" || name == "MicrochipSpeechVoices" || name == "MicrochipStopSpeech" ||
            name == "MicrochipKokoroSpeak" || name == "MicrochipKokoroAvailable" || name == "MicrochipKokoroVoices" ||
            name == "MicrochipDiscordMic"
          ) {
            ASSERT_EQ(set, &moho::SCR_UserLuaInitSet());
            form->Run(&state);
          }
        }
      }
    }
  };
} // namespace

TEST_F(
  ChatSpeech,
  RejectsInvalidDiscordMicMessages
)
{
  Run(R"(
    assert(MicrochipDiscordMic(nil) == nil)
    assert(MicrochipDiscordMic('') == nil)
    assert(MicrochipDiscordMic('first\nsecond') == nil)
    assert(MicrochipDiscordMic(string.rep('a', 1025)) == nil)
  )");
}

TEST_F(
  ChatSpeech,
  ListsEnglishKokoroVoicesInWorkerOrder
)
{
  Run(R"(
    local voices = MicrochipKokoroVoices()
    local seen = {}
    local count = 0
    for i, key in ipairs(voices) do
        assert(string.find(key, '^[ab][fm]_[a-z]+$') and not seen[key])
        seen[key] = true
        if i > 5 then assert(voices[i - 1] < key) end
        count = count + 1
    end
    assert(count == 28)
    assert(voices[1] == 'af_heart' and voices[2] == 'bf_emma')
    assert(voices[3] == 'af_bella' and voices[4] == 'am_michael')
    assert(voices[5] == 'af_alloy' and voices[28] == 'bm_lewis')
  )");
}

TEST_F(
  ChatSpeech,
  RejectsInvalidChatAndSettings
)
{
  Run(R"(
    assert(type(MicrochipSpeechVoices()) == 'table')
    assert(not MicrochipSpeak())
    assert(not MicrochipSpeak('', 0, 80, 0))
    assert(not MicrochipSpeak('hidden\000text', 0, 80, 0))
    assert(not MicrochipSpeak(string.char(255), 0, 80, 0))
    assert(not MicrochipSpeak(string.rep('x', 2049), 0, 80, 0))
    assert(not MicrochipSpeak('hello', -1, 80, 0))
    assert(not MicrochipSpeak('hello', 0, 101, 0))
    assert(not MicrochipSpeak('hello', 0, 80, 0.5))
    assert(not MicrochipSpeak('hello', 0, 80, -11))
    assert(type(MicrochipKokoroAvailable()) == 'boolean')
    assert(not MicrochipKokoroSpeak('hello', 'af_heart', 0, 0))
    assert(not MicrochipKokoroSpeak('hello', 'af_heart', 0, 0, -1))
    assert(not MicrochipKokoroSpeak('hello', 'af_heart', 101, 0, 0))
    assert(not MicrochipKokoroSpeak('hello', 'af_heart', 0, 11, 0))
    assert(not MicrochipKokoroSpeak('hello', 'af_heart\000other', 0, 0, 0))
    assert(not MicrochipKokoroSpeak('hello', 'other', 0, 0, 0))
    assert(not MicrochipKokoroSpeak(string.char(255), 'af_heart', 0, 0, 0))
    assert(not MicrochipKokoroSpeak('no\000text', 'af_heart', 0, 0, 0))
    assert(not MicrochipKokoroSpeak(string.rep('a', 2049), 'af_heart', 0, 0, 0))
    MicrochipStopSpeech()
  )");
}

TEST_F(
  ChatSpeech,
  NeuralQueueIsBoundedAndCanBeCleared
)
{
  if (!moho::KokoroVoice::Installed()) {
    GTEST_SKIP() << "A missing runtime can complete fallback requests immediately";
  }
  Run(R"(
    local queued = 0
    for i = 1, 10 do
        if MicrochipKokoroSpeak('Energy please', 'af_heart', 0, 2, 0) then queued = queued + 1 end
    end
    MicrochipStopSpeech()
    assert(queued >= 3 and queued <= 4)
    assert(MicrochipKokoroSpeak('Good game', MicrochipKokoroVoices()[28], 0, 0, 0))
    MicrochipStopSpeech()
  )");
}

TEST(
  ChatSpeechHelper,
  InstalledWorkerSynthesizesMutedRequestsAndRestartsAfterCancellation
)
{
  if (!moho::KokoroVoice::Installed()) {
    GTEST_SKIP() << "Optional Kokoro runtime is not installed";
  }
  moho::KokoroVoice worker;
  ASSERT_TRUE(worker.Speak("Energy please", 0, 0, 2, {}));
  EXPECT_TRUE(worker.Speak("Commander\nunder attack", 1, 0, 0, {}));
  std::stop_source cancel;
  std::jthread interrupt([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    cancel.request_stop();
  });
  EXPECT_FALSE(worker.Speak("Can you cover the north side please?", 2, 0, 0, cancel.get_token()));
  EXPECT_TRUE(worker.Speak("Good game", 3, 0, 0, {}));
  EXPECT_TRUE(worker.Speak("Good game", 27, 0, 0, {}));
}

TEST_F(
  ChatSpeech,
  QueuesAndStopsMutedSpeechWithAnInstalledWindowsVoice
)
{
  if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) {
    GTEST_SKIP() << "COM unavailable";
  }
  if (!Bool("return type(MicrochipSpeechVoices()[1]) == 'string'")) {
    CoUninitialize();
    GTEST_SKIP() << "No installed desktop speech voice";
  }
  // Zero volume applies only to this speech object. Never change system audio for a test.
  Run(R"(
    local ok = MicrochipSpeak('<literal chat>', 1, 0, 0)
    MicrochipStopSpeech()
    assert(ok)
  )");
  CoUninitialize();
}
