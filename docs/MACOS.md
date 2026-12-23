# Forged Alliance (scfa-re) on a Mac

scfa-re has no macOS download yet, so the Mac app is built on your Mac from the source, once per release. The result is a normal app, **Forged Alliance (scfa-re)**, in Applications with the project's icon in the Dock. FAF's client isn't needed: the app downloads FAF's game files itself the first time it opens. The macOS client is still in progress (#273), so expect rough edges.

> Build it for yourself; hand out only the releases. The app you build is for your own Mac: the [licence](../LICENSE) lets you build and run the engine, but only the project's own signed releases may be passed on to others.

## You need

- An Apple silicon Mac (M1 or later) with macOS 14 or newer, and room for the build: it compiles DXC and FFmpeg as well as the engine.
- Apple clang 17.0.0, the compiler the project pins so that games play out bit for bit as on other players' computers: Xcode 16.4 to 26.3 or their Command Line Tools. On a macOS that none of those run on, see [Another compiler](#another-compiler).
- **Supreme Commander: Forged Alliance** from Steam or GOG, with its files on this Mac ([Getting the game files](#getting-the-game-files)).
- A free [FAF account](https://www.faforever.com).

## Build the app

In Terminal:

```sh
git clone --recursive https://github.com/Draiget/scfa-re.git
cd scfa-re
tools/release/macos/build.sh --open
```

[tools/release/macos/build.sh](../tools/release/macos/build.sh) gets what the build needs (Apple's Command Line Tools: macOS opens their installer, then run it again; CMake and Ninja from Homebrew, or a private copy when Homebrew isn't there), builds the app in `build/macos-client` and copies it into Applications (`~/Applications` when `/Applications` isn't writable). `--open` starts it afterwards; `--help` lists the other options.

The same app from CMake alone, without the installing:

```sh
cmake --preset macos-clang-arm64-release -B build/macos-client -DSCFA_POSIX_CLIENT=ON
cmake --build build/macos-client --target scfa_macos_app
```

### Playing with others

Multiplayer needs every player on the same engine. The checkout above is the newest code, which can differ from what Windows and Linux players run. To build the release they have, the one [Releases](https://github.com/Draiget/scfa-re/releases/latest) shows as the latest:

```sh
tools/release/macos/build.sh --latest-release --open
```

It clones that release beside this checkout (`../scfa-re-<tag>`) and builds it with that release's own copy of the script, which releases carry from the first one after the script was added. When a new release comes out, run it again. Your settings and FAF's files stay. Finder's **Get Info** on the app shows which build it is, under **Version**.

## Play

Open **Forged Alliance (scfa-re)** from Applications, Launchpad or Spotlight. The first time:

1. It looks for Forged Alliance: in FAF's settings, `~/Games/scfa/ForgedAlliance`, Steam, and Steam or GOG inside a CrossOver or Whisky bottle. When it finds none, it asks for the folder that holds `gamedata`, `fonts` and `sounds`.
2. It asks to download FAF's game files (about 1 GB). Your browser opens FAF's sign-in page with a code filled in: sign in and approve it. A notification says when the download is done, and the game starts. The game keeps that sign-in for playing online.

After that the app goes straight into the game, whose own launcher keeps FAF's game files up to date.

The first time you host a game **On my PC**, macOS may ask whether `server` may accept incoming connections: allow it, or other players can't join.

## Getting the game files

The engine needs Forged Alliance's data: its `gamedata`, `fonts`, `sounds`, `movies` and `maps` folders. The game itself is for Windows, but only its data is used, so it just has to be on the Mac. `~/Games/scfa/ForgedAlliance` is found without asking.

- **From a Windows PC:** copy the whole install folder, for example `C:\Program Files (x86)\Steam\steamapps\common\Supreme Commander Forged Alliance`.
- **Steam, without a PC:** SteamCMD can download the Windows files; Forged Alliance is Steam app 9420. SteamCMD asks for your password and Steam Guard code itself: never put the password in the command.

  ```sh
  brew install --cask steamcmd
  steamcmd +@sSteamCmdForcePlatformType windows +force_install_dir ~/Games/scfa/ForgedAlliance +login YOUR_STEAM_NAME +app_update 9420 validate +quit
  ```

- **GOG:** download the Windows offline installer from your GOG library and unpack it. If the files land one folder down, move them up so that `gamedata` sits directly in `ForgedAlliance`.

  ```sh
  brew install innoextract
  innoextract --gog -d ~/Games/scfa/ForgedAlliance ~/Downloads/setup_supreme_commander_forged_alliance_*.exe
  ```

- **CrossOver or Whisky:** a copy installed in a bottle through Steam or GOG is found by itself.

## Where things are

| What | Where |
|---|---|
| The app | `/Applications/Forged Alliance (scfa-re).app` (or `~/Applications`) |
| FAF's game files | `~/.faforever`, shared with FAF's own client |
| The app's settings | `~/Library/Application Support/scfa-re/app.conf`: `FA=`, `FAF=` and `ARGS=` lines |
| The game's own settings, sign-in and caches | `~/Library/Application Support` and `~/Library/Caches` |
| Logs and crash reports | `~/Library/Logs/scfa-re/`: `launcher.log` (the app's start and FAF's download), `game.log`, and `scfa_crash_<date>.txt` after a crash |

- **Another game folder:** delete `app.conf`, and the app asks again.
- **Window size and other switches:** edit `ARGS=` in `app.conf`, for example `ARGS=/windowed 2880 1800`. Sizes are in pixels, so on a Retina display 2048×1280 is a 1024×640 window.

## Troubleshooting

- **The app quits at once, or shows a dialog about a missing file:** read `~/Library/Logs/scfa-re/launcher.log` and `game.log`. After a crash, a `scfa_crash_<date>.txt` sits in the same folder: attach it and `game.log` to an [issue](https://github.com/Draiget/scfa-re/issues) and say it is the macOS build.
- **FAF's sign-in code expired, or the download stopped:** open the app again. Files that already finished are kept.
- **"Apple clang X differs from the pinned 17.0.0":** see [Another compiler](#another-compiler).
- **`ld: tapi error: malformed file ... unknown architecture arm64e`:** the compiler and the macOS SDK came from different Xcodes, for example after a macOS update brought newer Command Line Tools. The build takes the SDK from the compiler's own Xcode, so this means `-DCMAKE_OSX_SYSROOT` names another one: leave it out.
- **macOS says the app is from an unidentified developer:** it is signed for your Mac only; right-click it, choose **Open**, and confirm.

### Another compiler

`tools/release/macos/build.sh --unpinned` builds with whatever Apple clang the active Xcode has. The app works, but the simulation may then differ from other players' in replays and multiplayer. To get the pinned compiler, install Xcode 16.4 (or 26.0 to 26.3) and select it: `sudo xcode-select -s /Applications/Xcode_16.4.app`. Apple supports none of those on macOS 27; #827 tracks a compiler for it.

## What the app holds

The build makes it with `cmake/ScfaMacosApp.cmake`:

| In `Contents/` | What |
|---|---|
| `MacOS/ForgedAlliance` | the app's start ([tools/release/macos/launcher.sh](../tools/release/macos/launcher.sh)): finds the game and FAF's files, prepares FAF's init folder as Linux's `scfa-launch` does, then becomes the game |
| `MacOS/scfa_client` | the engine |
| `MacOS/server` | the server the game starts to host a game On my PC |
| `MacOS/scfa-re-setup` | downloads FAF's game files after a FAF sign-in (`scfa-re-setup --help`) |
| `MacOS/libMoltenVK.dylib`, `libdxcompiler.dylib` | Vulkan on Metal, and the shader compiler |
| `MacOS/scfa`, `scfa-lua.nx2` | the engine's own Lua and FAF interface fixes |
| `Resources/AppIcon.icns`, `Info.plist` | the icon (`docs/images/logo.png`) and the version |

CMake options: `SCFA_MACOS_APP_NAME` (the app's name), `SCFA_MACOS_APP_SERVER=OFF` (no server), `SCFA_MACOS_SIGN_IDENTITY` (`-` signs for this Mac only; a Developer ID identity also turns on the hardened runtime that notarization asks for, not tried yet: #272).

The build scripts started from ones Warren wrote for his own Mac.
