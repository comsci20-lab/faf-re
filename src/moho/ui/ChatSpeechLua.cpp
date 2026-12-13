// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// Engine addition. Local speech belongs to the user UI and never enters a sim state or the chat transport.
#if FAFRE_PLATFORM_WINDOWS
#include <Windows.h>
#include <sapi.h>
#include <wrl/client.h>

#include <cmath>
#include <cstring>
#include <string>

#include "gpg/core/containers/String.h"
#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaInitForm.h"

namespace
{
  using Microsoft::WRL::ComPtr;

  // WinApp initialises COM on the UI thread. SAPI owns the audio thread and the asynchronous utterance queue.
  ComPtr<ISpVoice> voice;
  int voiceIndex = 0;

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
        lua_pushstring(L, name && *name ? gpg::STR_WideToUtf8(name).c_str() : "Unnamed voice");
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

  int StopSpeech(
    lua_State*
  )
  {
    Silence();
    return 0;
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

  bool Speak(
    lua_State* L
  )
  {
    if (
      lua_gettop(L) != 4 || lua_type(L, 1) != LUA_TSTRING || !ValidNumber(L, 2, 0, 255) || !ValidNumber(L, 3, 0, 100) ||
      !ValidNumber(L, 4, -10, 10)
    ) {
      return false;
    }
    const char* text = lua_tostring(L, 1);
    const auto size = lua_strlen(L, 1);
    if (size == 0 || size > 2048 || std::memchr(text, 0, size)) {
      return false;
    }
    wchar_t wide[2049];
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, static_cast<int>(size), wide, 2048);
    if (!length || !SelectVoice(static_cast<int>(lua_tonumber(L, 2)))) {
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
    return SUCCEEDED(voice->SetVolume(static_cast<USHORT>(lua_tonumber(L, 3)))) &&
      SUCCEEDED(voice->SetRate(static_cast<long>(lua_tonumber(L, 4)))) &&
      SUCCEEDED(voice->Speak(wide, SPF_ASYNC | SPF_IS_NOT_XML, nullptr));
  }

  int SpeakChat(
    lua_State* L
  )
  {
    lua_pushboolean(L, Speak(L) ? 1 : 0);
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
#endif
