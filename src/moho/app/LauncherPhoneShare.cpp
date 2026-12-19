// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// Added in our engine implementation: Share to phone, the launcher's side of src/online/PhoneShare.h, for its Options
// tab (data/scfa/modules/lua/ui/launcher/phonepage.lua; docs/PHONE_SHARE.md). The share gives Forged Alliance's
// folder that FAF's fa_path.lua names and FAF's game files from the data folder the game runs on, so the Android app
// is set up from this computer. Not in the Android build: there the phone is the share's other side.

#include "platform/PlatformDefines.h"

#if !SCFA_PLATFORM_ANDROID // the phone is the share's other side: the app takes the files (PcShare.java)

#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "scfa/core/utils/Logging.h"
#include "lua/LuaObject.h"
#include "moho/app/LauncherPaths.h"
#include "moho/app/OnlineLauncher.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "online/PhoneShare.h"
#include "online/QrCode.h"
#include "online/link/LinkSocket.h"
#include "scfa/core/containers/String.h"
#include "update/FafGameFiles.h"
#include "update/Utf8Path.h"

namespace
{
  /** The one share; Lua calls it on the game's thread only, and its own threads end in Stop (or at exit). */
  scfa::online::PhoneShare gShare;

  void SetField(
    lua_State* const L,
    const char* const key,
    const std::string& value
  )
  {
    lua_pushstring(L, key);
    lua_pushstring(L, value.c_str());
    lua_rawset(L, -3);
  }

  void SetField(
    lua_State* const L,
    const char* const key,
    const double value
  )
  {
    lua_pushstring(L, key);
    lua_pushnumber(L, static_cast<lua_Number>(value));
    lua_rawset(L, -3);
  }

  void SetBool(
    lua_State* const L,
    const char* const key,
    const bool value
  )
  {
    lua_pushstring(L, key);
    lua_pushboolean(L, value ? 1 : 0);
    lua_rawset(L, -3);
  }

  void SetStrings(
    lua_State* const L,
    const char* const key,
    const std::vector<std::string>& values
  )
  {
    lua_pushstring(L, key);
    lua_newtable(L);
    int index = 1;
    for (const std::string& value : values) {
      lua_pushstring(L, value.c_str());
      lua_rawseti(L, -2, index++);
    }
    lua_rawset(L, -3);
  }

  int Fail(
    lua_State* const L,
    const std::string& why
  )
  {
    lua_pushboolean(L, 0);
    lua_pushstring(L, why.c_str());
    return 2;
  }

  /** FAF's data folder the game's files come from: the first of the game's that holds FAF's init file. */
  std::filesystem::path FafFolder()
  {
    for (const std::filesystem::path& folder : moho::FafDataFolders(moho::ONLINE_InitFiles())) {
      std::error_code error;
      if (std::filesystem::is_regular_file(folder / "bin" / "init_faf.lua", error)) {
        return folder;
      }
    }
    return {};
  }

  /** Forged Alliance's folder: `fa_path` in the fa_path.lua beside FAF's bin folder, as FAF's init file reads it. */
  std::expected<std::filesystem::path, std::string> GameFolder(
    const std::filesystem::path& faf
  )
  {
    std::ifstream in(faf / "fa_path.lua", std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    const auto folder = in ? scfa::update::ReadLuaString(text, "fa_path") : std::unexpected(std::string());
    if (!folder || folder->empty()) {
      return std::unexpected(
        "No fa_path.lua naming Forged Alliance's folder in " + moho::PathToUtf8(faf) +
        ": start the game once from FAF's client"
      );
    }
    return moho::PathFromUtf8(*folder);
  }

  /** The computer's network name for the app's list; "Computer" when it has none. */
  std::string ComputerName()
  {
#if SCFA_PLATFORM_WINDOWS // gethostname's name is in the ANSI code page: a non-ASCII one wouldn't be UTF-8 in the JSON
    wchar_t wide[256] = {};
    DWORD size = static_cast<DWORD>(std::size(wide));
    if (::GetComputerNameExW(ComputerNameDnsHostname, wide, &size) != FALSE && size > 0) {
      return scfa::STR_WideToUtf8(wide).to_std();
    }
    return "Computer";
#else
    char name[256] = {};
    if (gethostname(name, sizeof(name) - 1) != 0 || name[0] == '\0') {
      return "Computer";
    }
    return name;
#endif
  }

  int StartBody(
    lua_State* const L
  )
  {
    if (!scfa::online::link::SocketsInit()) {
      return Fail(L, "the network didn't start");
    }
    const std::filesystem::path faf = FafFolder();
    if (faf.empty()) {
      return Fail(L, "The game doesn't run on FAF's game files: start it once from FAF's client");
    }
    const auto game = GameFolder(faf);
    if (!game) {
      return Fail(L, game.error());
    }
    auto files = scfa::online::PhoneShareFiles(*game, faf);
    if (!files) {
      return Fail(L, files.error());
    }
    std::uint64_t bytes = 0;
    bool gamedata = false;
    for (const scfa::online::PhoneShareFile& file : *files) {
      bytes += file.size;
      gamedata = gamedata || file.name.starts_with("fa/gamedata/");
    }
    if (!gamedata) {
      return Fail(L, "No Forged Alliance game files in " + moho::PathToUtf8(*game));
    }
    const int count = static_cast<int>(files->size());
    scfa::online::PhoneShareSettings settings;
    settings.files = std::move(*files);
    settings.alias = ComputerName();
    if (const auto started = gShare.Start(std::move(settings)); !started) {
      return Fail(L, started.error());
    }
    scfa::Logf(
      "PHONE SHARE: %d files, %llu MB, on port %u",
      count,
      static_cast<unsigned long long>(bytes >> 20),
      static_cast<unsigned>(gShare.State().port)
    );
    lua_pushboolean(L, 1);
    return 1;
  }

  int StopBody(
    lua_State* const
  )
  {
    gShare.Stop();
    return 0;
  }

  int StateBody(
    lua_State* const L
  )
  {
    const scfa::online::PhoneShareState state = gShare.State();
    lua_newtable(L);
    SetBool(L, "running", state.running);
    SetField(L, "stopped", state.stopped);
    SetField(L, "port", static_cast<double>(state.port));
    SetField(L, "pin", state.pin);
    SetField(L, "phone", state.phone);
    SetField(L, "sent", static_cast<double>(state.sent));
    SetField(L, "filesSent", static_cast<double>(state.filesSent));
    SetField(L, "total", static_cast<double>(state.total));
    SetField(L, "files", static_cast<double>(state.files));
    SetBool(L, "announcing", state.announcing);
    SetStrings(L, "addresses", state.running ? scfa::online::PhoneShareAddresses() : std::vector<std::string>());
    return 1;
  }

  int QrBody(
    lua_State* const L
  )
  {
    if (!lua_isstring(L, 1)) {
      lua_pushnil(L);
      lua_pushstring(L, "no text for the code");
      return 2;
    }
    const auto code = scfa::online::EncodeQr(lua_tostring(L, 1));
    if (!code) {
      lua_pushnil(L);
      lua_pushstring(L, code.error().c_str());
      return 2;
    }
    std::vector<std::string> rows;
    for (int y = 0; y < code->size; ++y) {
      std::string row;
      for (int x = 0; x < code->size; ++x) {
        row += code->Dark(x, y) ? '#' : '.';
      }
      rows.push_back(std::move(row));
    }
    lua_newtable(L);
    SetField(L, "size", static_cast<double>(code->size));
    SetStrings(L, "rows", rows);
    return 1;
  }

  template <int (*Body)(lua_State*)>
  int Binding(
    lua_State* const luaContext
  )
  {
    LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(luaContext);
    return state != nullptr && state->m_state != nullptr ? Body(state->m_state) : 0;
  }

  void RegisterPhoneShareBindings()
  {
    static moho::CScrLuaBinder start(
      moho::SCR_UserLuaInitSet(),
      "ScfaPhoneShare_Start",
      &Binding<&StartBody>,
      nullptr,
      "<global>",
      "bool, string ScfaPhoneShare_Start() - shares Forged Alliance's and FAF's game files with the Android app on "
      "this network (ScfaPhoneShare_State); false and why not."
    );
    static moho::CScrLuaBinder stop(
      moho::SCR_UserLuaInitSet(),
      "ScfaPhoneShare_Stop",
      &Binding<&StopBody>,
      nullptr,
      "<global>",
      "ScfaPhoneShare_Stop() - stops the share; a transfer under way ends."
    );
    static moho::CScrLuaBinder state(
      moho::SCR_UserLuaInitSet(),
      "ScfaPhoneShare_State",
      &Binding<&StateBody>,
      nullptr,
      "<global>",
      "table ScfaPhoneShare_State() - {running, stopped, port, pin, phone, sent, filesSent, total, files, announcing, "
      "addresses}."
    );
    static moho::CScrLuaBinder qr(
      moho::SCR_UserLuaInitSet(),
      "ScfaPhoneShare_Qr",
      &Binding<&QrBody>,
      nullptr,
      "<global>",
      "table ScfaPhoneShare_Qr(text) - a QR code of the text: {size, rows}, each row a string of # (dark) and . "
      "(light); nil and why when it's too long."
    );
  }

  struct PhoneShareLuaFuncDefBootstrap
  {
    PhoneShareLuaFuncDefBootstrap()
    {
      RegisterPhoneShareBindings();
    }
  };

  PhoneShareLuaFuncDefBootstrap gPhoneShareLuaFuncDefBootstrap;
} // namespace

#endif // !SCFA_PLATFORM_ANDROID
