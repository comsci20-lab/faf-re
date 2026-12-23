#!/bin/bash
# Builds "Forged Alliance (scfa-re).app" from this checkout on an Apple silicon Mac and copies it into Applications
# (/Applications, or ~/Applications when that isn't writable). docs/MACOS.md is the guide.
#
#   tools/release/macos/build.sh [--latest-release] [--no-install] [--open] [--no-server] [--unpinned]
#
#   --latest-release  build the latest release, the engine Windows and Linux players have (multiplayer needs the
#                     same one), in its own clone beside this checkout (../scfa-re-<tag>), with that release's
#                     copy of this script; without it, this checkout is built as it is
#   --no-install      leave the app in build/macos-client only
#   --open            start the app when it is installed
#   --no-server       leave out the server that hosts a game On my PC (left out by itself, with a warning, when
#                     it doesn't build)
#   --unpinned        accept an Apple clang other than the pinned one: replays and multiplayer may then not match
#                     other players' (SCFA_MACOS_ALLOW_UNPINNED_TOOLCHAIN)
#
# It gets what the build needs first: Apple's Command Line Tools (macOS opens their installer), CMake and Ninja (from
# Homebrew when it is there, else a private copy in ~/Library/Caches/scfa-re/build-tools) and the submodules. The
# build itself is CMake's (target scfa_macos_app, cmake/ScfaMacosApp.cmake) in build/macos-client; the first one
# also builds DXC and FFmpeg and takes a while.
set -euo pipefail

install=1
open=0
latest=0
server=ON
extra=()
pass=()
for arg in "$@"; do
  [ "$arg" = --latest-release ] || pass+=("$arg")
  case "$arg" in
    --latest-release) latest=1 ;;
    --no-install) install=0 ;;
    --open) open=1 ;;
    --no-server) server=OFF ;;
    --unpinned) extra+=(-DSCFA_MACOS_ALLOW_UNPINNED_TOOLCHAIN=ON) ;;
    -h|--help) sed -n '2,/^set -euo/{/^set -euo/d;s/^# \{0,1\}//;p;}' "$0"; exit 0 ;;
    *) echo "unknown option: $arg (see --help)" >&2; exit 2 ;;
  esac
done
repo="$(cd "$(dirname "$0")/../../.." && pwd -P)"
build="$repo/build/macos-client"

if [ "$latest" = 1 ]; then
  tag="$(curl -fsSIL -o /dev/null -w '%{url_effective}' https://github.com/Draiget/scfa-re/releases/latest | sed -n 's#.*/releases/tag/##p')"
  [ -n "$tag" ] || { echo "Couldn't read the latest release from GitHub." >&2; exit 1; }
  clone="$(dirname "$repo")/scfa-re-$tag"
  [ -d "$clone/.git" ] || git clone --recursive --branch "$tag" https://github.com/Draiget/scfa-re.git "$clone"
  if [ ! -x "$clone/tools/release/macos/build.sh" ]; then
    echo "Release $tag came out before the Mac app's build script: build a newer release, or this checkout without --latest-release." >&2
    exit 1
  fi
  echo "Building release $tag in $clone"
  exec "$clone/tools/release/macos/build.sh" ${pass[@]+"${pass[@]}"}
fi

echo "== What the build needs =="
[ "$(uname -s)" = Darwin ] && [ "$(uname -m)" = arm64 ] || { echo "This builds on an Apple silicon Mac only." >&2; exit 1; }
if ! xcode-select -p >/dev/null 2>&1; then
  xcode-select --install 2>/dev/null || true
  echo "Apple's Command Line Tools are needed: macOS has opened their installer. Install them, then run this again." >&2
  exit 1
fi
tools="$HOME/Library/Caches/scfa-re/build-tools"
export PATH="$tools/bin:$PATH"
if ! command -v cmake >/dev/null || ! command -v ninja >/dev/null; then
  if command -v brew >/dev/null; then
    echo "Installing CMake and Ninja with Homebrew"
    brew install cmake ninja
  else
    echo "Installing CMake and Ninja into $tools"
    /usr/bin/python3 -m venv "$tools"
    "$tools/bin/pip" install --quiet --upgrade pip cmake ninja
  fi
fi
cmake --version | head -n 1
echo "ninja $(ninja --version)"
echo "clang: $(env -u SDKROOT xcrun --find clang++) ($(env -u SDKROOT xcrun clang++ --version | head -n 1))"
git -C "$repo" submodule update --init --recursive

echo "== Configuring the client in $build =="
# A build folder whose compiler or SDK isn't the active Xcode's starts over: CMake keeps both from its first configure
# (the toolchain file takes the SDK from the compiler's own Xcode), and a mismatched pair fails the link.
fresh=()
if [ -f "$build/CMakeCache.txt" ]; then
  cached_cxx="$(sed -n 's/^CMAKE_CXX_COMPILER:[A-Z]*=//p' "$build/CMakeCache.txt")"
  cached_sdk="$(sed -n 's/^CMAKE_OSX_SYSROOT:[A-Z]*=//p' "$build/CMakeCache.txt")"
  if [ "$cached_cxx" != "$(env -u SDKROOT xcrun --find clang++)" ] ||
     [ "$cached_sdk" != "$(env -u SDKROOT xcrun --show-sdk-path)" ]; then
    fresh=(--fresh)
  fi
fi
configure() { # $1: ON or OFF, whether the app holds the server
  cmake --preset macos-clang-arm64-release -B "$build" ${fresh[@]+"${fresh[@]}"} -DSCFA_POSIX_CLIENT=ON \
    "-DSCFA_MACOS_APP_SERVER=$1" ${extra[@]+"${extra[@]}"}
  fresh=()
}
configure "$server"

echo "== Building the app =="
if [ "$server" = ON ] && ! cmake --build "$build" --target server; then
  echo "WARNING: the server didn't build on this Mac. The app is made without it: everything but hosting a game" >&2
  echo "On my PC works. Please report the error above in an issue." >&2
  configure OFF
fi
cmake --build "$build" --target scfa_macos_app
name="$(sed -n 's/^SCFA_MACOS_APP_NAME:[A-Z]*=//p' "$build/CMakeCache.txt")"
app="$build/$name.app"
[ -d "$app" ] || { echo "The build made no $app" >&2; exit 1; }
echo "Built: $app"
[ "$install" = 1 ] || exit 0

echo "== Installing =="
dest=/Applications
[ -w "$dest" ] || { dest="$HOME/Applications"; mkdir -p "$dest"; }
rm -rf "$dest/$name.app"
ditto "$app" "$dest/$name.app"
touch "$dest/$name.app" # so Finder and the Dock show the new icon
/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister -f \
  "$dest/$name.app" 2>/dev/null || true
echo "Installed: $dest/$name.app"
if [ "$open" = 1 ]; then
  open "$dest/$name.app"
fi
