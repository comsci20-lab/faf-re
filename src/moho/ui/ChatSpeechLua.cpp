// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// Engine addition. Local speech belongs to the user UI and never enters a sim state or the chat transport.
#include <Windows.h>
#include <sapi.h>
#include <wrl/client.h>

#include <cmath>
#include <condition_variable>
#include <deque>
#include <iterator>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

#include "scfa/core/containers/String.h"
#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/ui/KokoroVoice.h"

namespace
{
  using Microsoft::WRL::ComPtr;

  // The worker receives a zero-based index. Keep these in tools/kokoro-speech/worker.py order.
  constexpr std::string_view kKokoroVoices[] = {"af_heart", "bf_emma",    "af_bella",    "am_michael", "af_alloy",
                                                "af_aoede", "af_jessica", "af_kore",     "af_nicole",  "af_nova",
                                                "af_river", "af_sarah",   "af_sky",      "am_adam",    "am_echo",
                                                "am_eric",  "am_fenrir",  "am_liam",     "am_onyx",    "am_puck",
                                                "am_santa", "bf_alice",   "bf_isabella", "bf_lily",    "bm_daniel",
                                                "bm_fable", "bm_george",  "bm_lewis"};

  // Each COM apartment owns its own voice. The Kokoro worker only uses SAPI for local fallback.
  thread_local ComPtr<ISpVoice> voice;
  thread_local int voiceIndex = 0;

  ComPtr<IEnumSpObjectTokens> Voices()
  {
    ComPtr<ISpObjectTokenCategory> category;
    ComPtr<IEnumSpObjectTokens> tokens;
    if (
      SUCCEEDED(
        CoCreateInstance(__uuidof(SpObjectTokenCategory), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&category))
      ) &&
      SUCCEEDED(category->SetId(SPCAT_VOICES, FALSE))
    ) {
      category->EnumTokens(nullptr, nullptr, &tokens);
    }
    return tokens;
  }

  int SpeechVoices(
    lua_State* L
  )
  {
    lua_newtable(L);
    auto tokens = Voices();
    ULONG count = 0;
    if (tokens && SUCCEEDED(tokens->GetCount(&count))) {
      for (ULONG i = 0; i < count && i < 255; ++i) {
        ComPtr<ISpObjectToken> token;
        WCHAR* name = nullptr;
        if (SUCCEEDED(tokens->Item(i, &token)) && token) {
          token->GetStringValue(nullptr, &name);
        }
        // Preserve token indices for Lua's ipairs even when a voice has no display name.
        lua_pushnumber(L, static_cast<lua_Number>(i + 1));
        lua_pushstring(L, name && *name ? scfa::STR_WideToUtf8(name).c_str() : "Unnamed voice");
        CoTaskMemFree(name);
        lua_settable(L, -3);
      }
    }
    return 1;
  }

  void Silence()
  {
    if (voice) {
      voice->Speak(nullptr, SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
      voice.Reset();
    }
  }

  bool SelectVoice(
    int index
  )
  {
    if (voice && index == voiceIndex) {
      return true;
    }
    ComPtr<ISpVoice> next;
    if (FAILED(CoCreateInstance(__uuidof(SpVoice), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&next)))) {
      return false;
    }
    if (index > 0) {
      auto tokens = Voices();
      ComPtr<ISpObjectToken> selected;
      if (
        !tokens || FAILED(tokens->Item(static_cast<ULONG>(index - 1), &selected)) ||
        FAILED(next->SetVoice(selected.Get()))
      ) {
        return false;
      }
    }
    Silence();
    voice = std::move(next);
    voiceIndex = index;
    return true;
  }

  bool ValidNumber(
    lua_State* L,
    int position,
    int low,
    int high
  )
  {
    const auto value = lua_tonumber(L, position);
    return lua_type(L, position) == LUA_TNUMBER && value >= low && value <= high && std::floor(value) == value;
  }

  bool WindowsSpeech(
    std::string_view text,
    int index,
    int volume,
    int rate
  )
  {
    wchar_t wide[2049];
    const int length =
      MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), wide, 2048);
    if (!length || !SelectVoice(index)) {
      return false;
    }
    wide[length] = 0;
    SPVOICESTATUS status{};
    if (
      FAILED(voice->GetStatus(&status, nullptr)) ||
      (status.dwRunningState != SPRS_DONE && status.ulLastStreamQueued - status.ulCurrentStream >= 3)
    ) {
      return false;
    }
    // Untrusted chat is always literal text, including when it begins with an XML tag.
    return SUCCEEDED(voice->SetVolume(static_cast<USHORT>(volume))) &&
      SUCCEEDED(voice->SetRate(static_cast<long>(rate))) &&
      SUCCEEDED(voice->Speak(wide, SPF_ASYNC | SPF_IS_NOT_XML, nullptr));
  }

  struct Request
  {
    std::string text;
    int speaker;
    int volume;
    int rate;
    int fallback;
  };

  class Reader
  {
  public:
    ~Reader()
    {
      if (mThread.joinable()) {
        mThread.request_stop();
        Cancel();
        mThread.join();
      }
    }

    bool Queue(
      Request line
    )
    {
      std::lock_guard guard(mMutex);
      if (mLines.size() >= 3) {
        return false;
      }
      if (!mThread.joinable()) {
        mThread = std::jthread([this](std::stop_token stop) {
          Run(stop);
        });
      }
      mLines.push_back(std::move(line));
      mWake.notify_one();
      return true;
    }

    bool Busy()
    {
      std::lock_guard guard(mMutex);
      return mPlaying || !mLines.empty();
    }

    void Cancel()
    {
      std::lock_guard guard(mMutex);
      if (mThread.joinable()) {
        mLines.clear();
        mCancel.request_stop();
        mCancel = std::stop_source{};
        mReset = true;
        mWake.notify_one();
      }
    }

  private:
    void Run(
      std::stop_token stop
    )
    {
      const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
      std::optional<moho::KokoroVoice> kokoro;
      for (;;) {
        std::unique_lock lock(mMutex);
        mPlaying = false;
        mWake.wait(lock, [&] {
          return stop.stop_requested() || mReset || !mLines.empty();
        });
        if (stop.stop_requested()) {
          break;
        }
        if (mReset) {
          mReset = false;
          lock.unlock();
          kokoro.reset();
          Silence();
          continue;
        }
        mPlaying = true;
        auto line = std::move(mLines.front());
        mLines.pop_front();
        const auto cancel = mCancel.get_token();
        lock.unlock();

        if (!kokoro) {
          kokoro.emplace();
        }
        if (kokoro->Speak(line.text, line.speaker, line.volume, line.rate, cancel) || cancel.stop_requested() || !com) {
          continue;
        }
        // A missing voice or failed helper must not reorder this message behind the next one.
        if (
          WindowsSpeech(line.text, line.fallback, line.volume, line.rate) ||
          (line.fallback && WindowsSpeech(line.text, 0, line.volume, line.rate))
        ) {
          while (!cancel.stop_requested() && voice->WaitUntilDone(20) == S_FALSE) {}
        }
      }
      Silence();
      if (com) {
        CoUninitialize();
      }
    }

    std::mutex mMutex;
    std::condition_variable mWake;
    std::deque<Request> mLines;
    std::stop_source mCancel;
    bool mPlaying = false;
    bool mReset = false;
    std::jthread mThread;
  };

  Reader reader;

  int StopSpeech(
    lua_State*
  )
  {
    reader.Cancel();
    Silence();
    return 0;
  }

  bool Speak(
    lua_State* L,
    bool neural
  )
  {
    if (
      lua_gettop(L) != (neural ? 5 : 4) || lua_type(L, 1) != LUA_TSTRING || !ValidNumber(L, neural ? 5 : 2, 0, 255) ||
      !ValidNumber(L, 3, 0, 100) || !ValidNumber(L, 4, -10, 10)
    ) {
      return false;
    }
    const std::string_view text(lua_tostring(L, 1), lua_strlen(L, 1));
    if (text.empty() || text.size() > 2048 || text.contains('\0')) {
      return false;
    }
    const int windows = static_cast<int>(lua_tonumber(L, neural ? 5 : 2));
    const int volume = static_cast<int>(lua_tonumber(L, 3));
    const int rate = static_cast<int>(lua_tonumber(L, 4));
    if (!neural) {
      reader.Cancel();
      return WindowsSpeech(text, windows, volume, rate);
    }
    if (
      lua_type(L, 2) != LUA_TSTRING ||
      !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0)
    ) {
      return false;
    }
    const std::string_view speaker(lua_tostring(L, 2), lua_strlen(L, 2));
    for (int i = 0; i < std::ssize(kKokoroVoices); ++i) {
      if (speaker == kKokoroVoices[i]) {
        Silence();
        return reader.Queue({std::string(text), i, volume, rate, windows});
      }
    }
    return false;
  }

  int KokoroVoices(
    lua_State* L
  )
  {
    lua_newtable(L);
    int index = 1;
    for (auto key : kKokoroVoices) {
      lua_pushlstring(L, key.data(), key.size());
      lua_rawseti(L, -2, index++);
    }
    return 1;
  }

  int KokoroAvailable(
    lua_State* L
  )
  {
    lua_pushboolean(L, moho::KokoroVoice::Installed());
    return 1;
  }

  int SpeakKokoro(
    lua_State* L
  )
  {
    lua_pushboolean(L, Speak(L, true));
    return 1;
  }

  int SpeakChat(
    lua_State* L
  )
  {
    lua_pushboolean(L, Speak(L, false) ? 1 : 0);
    return 1;
  }

  template <int (*Body)(lua_State*)>
  int Binding(
    lua_State* context
  )
  {
    LuaPlus::LuaState* state = moho::SCR_ResolveBindingState(context);
    return state && state->m_state ? Body(state->m_state) : 0;
  }

  int Dictation(
    lua_State* L
  )
  {
    if (lua_gettop(L) != 1 || lua_type(L, 1) != LUA_TSTRING)
      return 0;
    SPVOICESTATUS status{};
    const bool speaking =
      reader.Busy() || (voice && SUCCEEDED(voice->GetStatus(&status, nullptr)) && status.dwRunningState != SPRS_DONE);
    const auto result = moho::KokoroVoice::Dictation(std::string_view(lua_tostring(L, 1), lua_strlen(L, 1)), speaking);
    lua_pushlstring(L, result.data(), result.size());
    return 1;
  }

  // The optional companion listens only while running. Never launch a helper,
  // log the text or fall back to local playback for a Discord message.
  int DiscordMic(lua_State* L)
  {
    if (lua_gettop(L) != 1 || lua_type(L, 1) != LUA_TSTRING)
      return 0;
    const std::string_view text(lua_tostring(L, 1), lua_strlen(L, 1));
    if (text.empty() || text.size() > 1024 || text.find_first_of("\r\n\0", 0, 3) != std::string_view::npos)
      return 0;
    const HANDLE pipe = CreateFileW(
      LR"(\\.\pipe\MicrochipDJMic.v1)", GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
      SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS, nullptr
    );
    DWORD written = 0;
    if (pipe != INVALID_HANDLE_VALUE) {
      WriteFile(pipe, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
      CloseHandle(pipe);
    }
    lua_pushboolean(L, written == text.size());
    return 1;
  }

  moho::CScrLuaBinder discordMic(
    moho::SCR_UserLuaInitSet(),
    "MicrochipDiscordMic",
    &Binding<DiscordMic>,
    nullptr,
    "<global>",
    "MicrochipDiscordMic(text) - submit outgoing chat to the running local DJ Discord Mic."
  );

  moho::CScrLuaBinder dictation(
    moho::SCR_UserLuaInitSet(),
    "MicrochipDictation",
    &Binding<Dictation>,
    nullptr,
    "<global>",
    "Poll the local voice chat helper in the UI."
  );

  moho::CScrLuaBinder kokoroVoices(
    moho::SCR_UserLuaInitSet(),
    "MicrochipKokoroVoices",
    &Binding<KokoroVoices>,
    nullptr,
    "<global>",
    "Supported English Kokoro voice keys, indexed from one."
  );
  moho::CScrLuaBinder kokoroAvailable(
    moho::SCR_UserLuaInitSet(),
    "MicrochipKokoroAvailable",
    &Binding<KokoroAvailable>,
    nullptr,
    "<global>",
    "Whether the optional local Kokoro runtime is installed."
  );
  moho::CScrLuaBinder kokoroSpeak(
    moho::SCR_UserLuaInitSet(),
    "MicrochipKokoroSpeak",
    &Binding<SpeakKokoro>,
    nullptr,
    "<global>",
    "bool MicrochipKokoroSpeak(text, speaker, volume, rate, windowsVoice) - queue offline chat speech."
  );
  moho::CScrLuaBinder voices(
    moho::SCR_UserLuaInitSet(),
    "MicrochipSpeechVoices",
    &Binding<SpeechVoices>,
    nullptr,
    "<global>",
    "Local Windows speech voices, indexed from one."
  );
  moho::CScrLuaBinder speak(
    moho::SCR_UserLuaInitSet(),
    "MicrochipSpeak",
    &Binding<SpeakChat>,
    nullptr,
    "<global>",
    "bool MicrochipSpeak(text, voice, volume, rate) - queue plain text. Voice zero uses the Windows default."
  );
  moho::CScrLuaBinder stop(
    moho::SCR_UserLuaInitSet(),
    "MicrochipStopSpeech",
    &Binding<StopSpeech>,
    nullptr,
    "<global>",
    "Stop speaking and discard queued chat."
  );
} // namespace
