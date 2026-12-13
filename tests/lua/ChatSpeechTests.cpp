// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#if FAFRE_PLATFORM_WINDOWS
#include <Windows.h>
#include <objbase.h>
#include <string_view>

#include "LuaTestSupport.h"
#include "moho/lua/CScrLuaInitForm.h"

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
          if (name == "MicrochipSpeak" || name == "MicrochipSpeechVoices" || name == "MicrochipStopSpeech") {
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
    MicrochipStopSpeech()
  )");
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
#endif
