// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// scfa-re-setup on Linux and macOS (Setup.h): FAF's data folder from the client's prefs, Steam's libraries in the home
// folder, glibc and the Vulkan loader, the running engine from /proc, and a menu entry that starts scfa-launch.
// Releases carry no macOS package: there setup brings FAF's game files only, for the app built on the Mac
// (cmake/ScfaMacosApp.cmake), and also looks for Forged Alliance in CrossOver's and Whisky's Windows bottles.

#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_POSIX

#include <sys/statvfs.h>
#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <system_error>
#include <thread>

#include "Setup.h"
#include "online/Json.h"
#include "platform/Process.h"
#include "update/Utf8Path.h"

namespace scfa::setup
{
  namespace
  {
#if SCFA_PLATFORM_LINUX // _LINUX: the package is built for glibc
    /**
     * The oldest glibc that the package's programs start with, the row `LINUX oldest-glibc` of
     * cmake/settings/tools.cmake. tools/release/linux/package.sh checks the build with the same row.
     */
    constexpr int kMinGlibcMajor = SCFA_OLDEST_GLIBC_MAJOR;
    constexpr int kMinGlibcMinor = SCFA_OLDEST_GLIBC_MINOR;
#endif

    std::filesystem::path Home()
    {
      std::filesystem::path home = moho::PathFromEnv("HOME");
      return home.empty() ? std::filesystem::path(".") : home;
    }

    std::filesystem::path DataHome()
    {
      const std::filesystem::path data = moho::PathFromEnv("XDG_DATA_HOME");
      return data.empty() ? Home() / ".local" / "share" : data;
    }

    bool IsDir(
      const std::filesystem::path& path
    )
    {
      std::error_code error;
      return std::filesystem::is_directory(path, error);
    }

#if SCFA_PLATFORM_LINUX // _LINUX: ldd and ldconfig, for glibc and libvulkan.so.1
    /** `name` in a folder of PATH (or one of `extra`), as a shell finds a program; empty when it isn't there. */
    std::string FindProgram(
      const std::string& name,
      const std::vector<std::string>& extra = {}
    )
    {
      std::vector<std::string> dirs;
      const char* const path = std::getenv("PATH");
      for (std::string_view rest = path != nullptr ? path : ""; !rest.empty();) {
        const std::size_t colon = rest.find(':');
        dirs.emplace_back(rest.substr(0, colon));
        rest = colon == std::string_view::npos ? std::string_view() : rest.substr(colon + 1);
      }
      dirs.insert(dirs.end(), extra.begin(), extra.end());
      for (const std::string& dir : dirs) {
        const std::string candidate = (dir.empty() ? std::string(".") : dir) + "/" + name;
        if (::access(candidate.c_str(), X_OK) == 0) {
          return candidate;
        }
      }
      return {};
    }
#endif

    /** The first string member named `key` anywhere in the JSON. */
    std::string FindJsonString(
      const scfa::online::JsonNode& node,
      const std::string& key
    )
    {
      using Kind = scfa::online::JsonNode::Kind;
      if (node.kind == Kind::Object) {
        if (const auto* const value = node.Get(key); value != nullptr && value->kind == Kind::String) {
          return value->text;
        }
        for (const auto& [name, child] : node.members) {
          if (std::string found = FindJsonString(child, key); !found.empty()) {
            return found;
          }
        }
      } else if (node.kind == Kind::Array) {
        for (const auto& child : node.items) {
          if (std::string found = FindJsonString(child, key); !found.empty()) {
            return found;
          }
        }
      }
      return {};
    }

    /**
     * The data folder FAF's client uses ("baseDataDirectory" in client.prefs), as scfa-launch reads it; the client may
     * write it relative to the home folder.
     */
    std::filesystem::path FafDataFromPrefs(
      const std::filesystem::path& home
    )
    {
      const auto prefs = scfa::online::ParseJson(ReadFile(home / ".faforever" / "client.prefs"));
      if (!prefs) {
        return {};
      }
      const std::string dir = FindJsonString(*prefs, "baseDataDirectory");
      if (dir.empty()) {
        return {};
      }
      if (dir.starts_with("~/")) {
        return home / dir.substr(2);
      }
      if (!IsDir(dir) && IsDir(home / dir)) {
        return home / dir;
      }
      return dir;
    }

    /** scfa-launch's arguments: only a FAF data folder given to setup; scfa-launch finds the default one itself. */
    std::vector<std::string> LaunchArgs(
      const System& s
    )
    {
      if (s.fafDataSet) {
        return {"--faf-data", moho::PathToUtf8(s.fafData)};
      }
      return {};
    }

    /** A path quoted for a .desktop file's Exec key. */
    std::string DesktopQuote(
      const std::string& path
    )
    {
      std::string out = "\"";
      for (const char c : path) {
        switch (c) {
        case '\\':
          out += "\\\\\\\\";
          break;
        case '"':
          out += "\\\\\"";
          break;
        case '`':
          out += "\\\\`";
          break;
        case '$':
          out += "\\\\$";
          break;
        case '%':
          out += "%%";
          break;
        default:
          out += c;
        }
      }
      return out + "\"";
    }

#if SCFA_PLATFORM_LINUX // _LINUX: glibc and libvulkan.so.1
    /** glibc's version from `ldd --version` (musl's ldd exits 1 and prints to stderr: both outputs are read). */
    std::expected<std::string, std::string> GlibcVersion()
    {
      const std::string ldd = FindProgram("ldd");
      if (ldd.empty()) {
        return std::unexpected(std::string("ldd isn't on PATH"));
      }
      const auto output = platform::process::Run(ldd, {"--version"}, std::chrono::seconds(10));
      if (!output) {
        return std::unexpected(output.error());
      }
      return ParseLddVersion(!output->out.empty() ? output->out : output->err);
    }

    bool VulkanLoader()
    {
      for (const char* const dir :
           {"/usr/lib/x86_64-linux-gnu", "/usr/lib64", "/usr/lib", "/lib/x86_64-linux-gnu", "/lib64"}) {
        if (FileExists(std::filesystem::path(dir) / "libvulkan.so.1")) {
          return true;
        }
      }
      const std::string ldconfig = FindProgram("ldconfig", {"/sbin", "/usr/sbin"});
      if (ldconfig.empty()) {
        return false;
      }
      const auto output = platform::process::Run(ldconfig, {"-p"}, std::chrono::seconds(10));
      return output && output->out.contains("libvulkan.so.1");
    }
#endif

#if SCFA_PLATFORM_MACOS // _MACOS: CrossOver and Whisky keep Windows programs in bottles under ~/Library
    /** The C: drive of every CrossOver and Whisky bottle, where a Windows Steam or GOG copy of the game sits. */
    std::vector<std::filesystem::path> BottleDrives()
    {
      std::vector<std::filesystem::path> drives;
      for (const std::filesystem::path& bottles :
           {Home() / "Library" / "Application Support" / "CrossOver" / "Bottles",
            Home() / "Library" / "Containers" / "com.isaacmarovitz.Whisky" / "Bottles"}) {
        std::error_code error;
        for (std::filesystem::directory_iterator it(bottles, error), end; !error && it != end; it.increment(error)) {
          if (IsDir(it->path() / "drive_c")) {
            drives.push_back(it->path() / "drive_c");
          }
        }
      }
      return drives;
    }
#endif
  } // namespace

  std::expected<System, std::string> NewSystem(
    const Options& o
  )
  {
#if SCFA_PLATFORM_LINUX // _LINUX: releases carry a Linux package, none for macOS yet
    if (o.x86) {
      return std::unexpected(std::string("--x86 is for Windows; the Linux engine is 64-bit only"));
    }
    const std::filesystem::path home = Home();
    std::filesystem::path faf = moho::PathFromUtf8(o.fafData);
    if (faf.empty()) {
      faf = FafDataFromPrefs(home);
    }
    if (faf.empty()) {
      faf = home / ".faforever";
    }
    std::filesystem::path dir = moho::PathFromUtf8(o.dir);
    if (dir.empty()) {
      dir = DataHome() / "faf-re" / "engine";
    }
    std::error_code error;
    System s;
    s.arch = "x64";
    s.fafData = std::filesystem::absolute(faf, error);
    s.fafDataSet = !o.fafData.empty();
    s.installDir = std::filesystem::absolute(dir, error);
    s.exeName = "ForgedAlliance";
    s.assetSuffix = "-linux-x64.tar.gz";
    if (error) {
      return std::unexpected(error.message());
    }
    return s;
#elif SCFA_PLATFORM_MACOS // _MACOS: no release package; the app is built on the Mac and holds setup
    if (o.x86) {
      return std::unexpected(std::string("--x86 is for Windows; the macOS engine is 64-bit only"));
    }
    if (!o.dir.empty() || !o.tag.empty() || !o.package.empty() || o.uninstall) {
      return std::unexpected(
        std::string(
          "releases carry no macOS package: on a Mac setup brings FAF's game files only, and the app is built "
          "from the source (docs/playing/MACOS.md)"
        )
      );
    }
    const std::filesystem::path home = Home();
    std::filesystem::path faf = moho::PathFromUtf8(o.fafData);
    if (faf.empty()) {
      faf = FafDataFromPrefs(home);
    }
    if (faf.empty()) {
      faf = home / ".faforever";
    }
    std::error_code error;
    System s;
    s.arch = "arm64";
    s.fafData = std::filesystem::absolute(faf, error);
    s.fafDataSet = !o.fafData.empty();
    s.exeName = "scfa_client";
    s.gameFilesOnly = true;
    if (error) {
      return std::unexpected(error.message());
    }
    return s;
#else
    (void)o;
    return std::unexpected(std::string("setup supports Windows, Linux and macOS; this system has no release package"));
#endif
  }

  std::vector<Check> PlatformChecks(
    const System&
  )
  {
    std::vector<Check> out;
#if SCFA_PLATFORM_LINUX // _LINUX: glibc and libvulkan.so.1; the macOS app carries its Vulkan (MoltenVK)
    if (const auto version = GlibcVersion(); !version) {
      out.push_back(
        {"glibc",
         false,
         false,
         "can't tell the version: " + version.error(),
         {"The engine needs a glibc-based system (Ubuntu 22.04, Debian 12, Mint 21, RHEL 9 or newer)."}}
      );
    } else if (!GlibcAtLeast(*version, kMinGlibcMajor, kMinGlibcMinor)) {
      out.push_back(
        {"glibc",
         false,
         false,
         *version + ", the engine needs " + std::to_string(kMinGlibcMajor) + "." + std::to_string(kMinGlibcMinor) +
           " or newer",
         {"Use Ubuntu 22.04, Debian 12, Mint 21, RHEL 9 or newer."}}
      );
    } else {
      out.push_back({"glibc", true, false, *version, {}});
    }
    if (VulkanLoader()) {
      out.push_back({"Vulkan", true, false, "libvulkan.so.1 found", {}});
    } else {
      out.push_back(
        {"Vulkan",
         false,
         true,
         "libvulkan.so.1 not found; the game draws with Vulkan",
         {"Install your distribution's Vulkan loader and driver (e.g. libvulkan1 and mesa-vulkan-drivers)."}}
      );
    }
#endif
    return out;
  }

  std::vector<std::string> WriteHint(
    const System&
  )
  {
    return {"Pick a folder you can write to with --dir DIR."};
  }

  std::vector<std::filesystem::path> SteamRoots()
  {
    const std::filesystem::path home = Home();
#if SCFA_PLATFORM_MACOS // _MACOS: Steam's folder on a Mac, and Windows Steam in a CrossOver or Whisky bottle
    std::vector<std::filesystem::path> roots = {home / "Library" / "Application Support" / "Steam"};
    for (const std::filesystem::path& drive : BottleDrives()) {
      roots.push_back(drive / "Program Files (x86)" / "Steam");
    }
    return roots;
#else
    return {
      home / ".steam" / "steam",
      home / ".local" / "share" / "Steam",
      home / ".var" / "app" / "com.valvesoftware.Steam" / ".local" / "share" / "Steam",
    };
#endif
  }

  std::filesystem::path FindFaInGog()
  {
#if SCFA_PLATFORM_MACOS // _MACOS: GOG's Windows copy in a CrossOver or Whisky bottle
    for (const std::filesystem::path& drive : BottleDrives()) {
      for (const std::filesystem::path& dir :
           {drive / "GOG Games" / "Supreme Commander Forged Alliance",
            drive / "Program Files (x86)" / "GOG Galaxy" / "Games" / "Supreme Commander Forged Alliance"}) {
        if (IsFaInstall(dir)) {
          return dir;
        }
      }
    }
#endif
    return {}; // GOG has no Linux build of Forged Alliance; a Wine prefix's copy is named with --fa-dir
  }

  std::filesystem::path DocumentsFolder()
  {
#if SCFA_PLATFORM_MACOS // _MACOS: the engine's Documents folder on a Mac (platform/posix/Win32Shim.cpp)
    return Home() / "Documents";
#else
    return {}; // no vault line on Linux; FAF's init file then looks in its own backup places
#endif
  }

  std::expected<std::uint64_t, std::string> FreeBytes(
    const std::filesystem::path& dir
  )
  {
    struct statvfs st{};
    if (::statvfs(dir.c_str(), &st) != 0) {
      return std::unexpected(std::error_code(errno, std::generic_category()).message());
    }
    return static_cast<std::uint64_t>(st.f_bavail) * st.f_frsize;
  }

  std::expected<bool, std::string> EngineRunning(
    const std::filesystem::path& exe
  )
  {
#if SCFA_PLATFORM_LINUX // _LINUX: /proc/<pid>/exe
    std::error_code error;
    std::filesystem::directory_iterator processes("/proc", error);
    if (error) {
      return std::unexpected(error.message());
    }
    const std::string want = exe.string();
    for (const auto& entry : processes) {
      const std::string name = entry.path().filename().string();
      if (name.empty() || name.find_first_not_of("0123456789") != std::string::npos) {
        continue;
      }
      std::error_code ignored;
      const std::filesystem::path target = std::filesystem::read_symlink(entry.path() / "exe", ignored);
      if (!ignored && (target.string() == want || target.string() == want + " (deleted)")) {
        return true;
      }
    }
    return false;
#else
    (void)exe;
    return false;
#endif
  }

  std::expected<std::vector<std::string>, std::string> CreateShortcuts(
    const System& s
  )
  {
    // A menu entry that starts scfa-launch, which finds the game's files at each start.
    const std::filesystem::path apps = DataHome() / "applications";
    std::error_code error;
    std::filesystem::create_directories(apps, error);
    if (error) {
      return std::unexpected(moho::PathToUtf8(apps) + ": " + error.message());
    }
    const std::filesystem::path entry = apps / "scfa-re.desktop";
    std::string command = DesktopQuote(moho::PathToUtf8(s.installDir / "scfa-launch"));
    for (const std::string& arg : LaunchArgs(s)) {
      command += " " + DesktopQuote(arg);
    }
    const std::string text = "[Desktop Entry]\nType=Application\nName=Forged Alliance (scfa-re)\n"
                             "Comment=The rebuilt Forged Alliance engine\n"
                             "Exec=" +
      command + "\nPath=" + moho::PathToUtf8(s.installDir) + "\nTerminal=false\nCategories=Game;StrategyGame;\n";
    {
      std::ofstream out(entry, std::ios::binary | std::ios::trunc);
      out << text;
      if (!out) {
        return std::unexpected("unwritable: " + moho::PathToUtf8(entry));
      }
    }
    using std::filesystem::perms;
    std::filesystem::permissions(
      entry,
      perms::owner_all | perms::group_read | perms::group_exec | perms::others_read | perms::others_exec,
      std::filesystem::perm_options::replace,
      error
    );
    return std::vector<std::string>{moho::PathToUtf8(entry)};
  }

  void AfterInstall(
    const System& s,
    const bool shortcut
  )
  {
    const std::string launch = moho::PathToUtf8(s.installDir / "scfa-launch");
    std::vector<std::string> args = {"--show"};
    for (const std::string& arg : LaunchArgs(s)) {
      args.push_back(arg);
    }
    const auto output = platform::process::Run(launch, args, std::chrono::seconds(60));
    std::printf("\nWhat scfa-launch finds:\n");
    std::string text = output ? output->out + output->err : output.error();
    while (!text.empty() && text.back() == '\n') {
      text.pop_back();
    }
    for (std::size_t at = 0; at <= text.size();) {
      std::size_t end = text.find('\n', at);
      if (end == std::string::npos) {
        end = text.size();
      }
      std::printf("  %s\n", text.substr(at, end - at).c_str());
      at = end + 1;
    }
    if (!output || output->exitCode != 0) {
      std::printf(
        "scfa-launch --show failed (%s); the game won't start until what it names is fixed.\n",
        output ? ("exit status " + std::to_string(output->exitCode)).c_str() : output.error().c_str()
      );
      return;
    }
    std::string how = launch;
    for (const std::string& arg : LaunchArgs(s)) {
      how += " " + arg;
    }
    std::printf(
      shortcut ? "\nStart it from the menu (\"Forged Alliance (scfa-re)\") or with:\n  %s\n"
               : "\nStart it with:\n  %s\n",
      how.c_str()
    );
    std::printf("If the game crashes, please attach its crash report and log to an issue at\n");
    std::printf("https://github.com/Draiget/scfa-re/issues.\n");
  }

  void PauseIfOwnConsole() {}

  void WaitForProcess(
    const long pid
  )
  {
#if SCFA_PLATFORM_LINUX // _LINUX: /proc/<pid>/stat
    for (;;) {
      std::ifstream in("/proc/" + std::to_string(pid) + "/stat");
      std::string stat((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      if (!in && stat.empty()) {
        return;
      }
      // pid (comm) state ...: the state follows the last ')'; a zombie no one reaped yet has ended too.
      if (
        const std::size_t close = stat.rfind(')');
        close != std::string::npos && close + 2 < stat.size() && stat[close + 2] == 'Z'
      ) {
        return;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
#else
    (void)pid;
#endif
  }
} // namespace scfa::setup

#endif
