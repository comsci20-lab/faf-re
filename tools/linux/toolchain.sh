#!/bin/bash
# Installs the Linux toolchain: clang, lld, libc++ and the profile and sanitizer runtimes of LLVM from apt.llvm.org, and
# CMake and Ninja of their own releases. Every Linux build uses it: the CI jobs (in the container of LINUX image),
# tools/linux/Dockerfile and anyone building by hand, on any Debian or Ubuntu that apt.llvm.org knows. The versions are
# those of cmake/settings/tools.cmake. What is here already and new enough (FLOOR there) stays, and no other LLVM is
# replaced: each has a folder of its own.
#
#   tools/linux/toolchain.sh            the toolchain
#   tools/linux/toolchain.sh --client   plus the headers SDL3 builds its X11, Wayland and audio
#                                       backends against (SCFA_LINUX_CLIENT), the packaging tools and ccache
#
# Why that old a system: cmake/settings/tools.cmake, at LINUX image. Its own archive has no new enough clang, so LLVM comes
# from LLVM's archive, in the image as one build of it; the archive key's fingerprint is checked before it is trusted.
set -euo pipefail
shopt -s inherit_errexit

# Prints what stands behind a word in the row of a tool: tool LINUX llvm RELEASE, tool ALL ninja "SHA256 linux-x64".
# There is no CMake yet that could read the file. In a checkout of Git for Windows, which WSL works in, its lines end with
# a carriage return.
tools=$(cd "$(dirname "$0")/../.." && pwd)/cmake/settings/tools.cmake
tool() {
  awk -v row="scfa_tool($1 $2 " -v key="$3 " '
    { sub(/\r$/, "") }
    /^scfa_[a-z_]+\(/ { inside = index($0, row) == 1; $0 = substr($0, length(row) + 1) }
    inside {
      sub(/^ +/, "")
      if (index($0, key) == 1) { value = substr($0, length(key) + 1); sub(/\)$/, "", value); print value; found = 1; exit }
    }
    END { exit !found }' "$tools" || {
    echo "toolchain.sh: $tools has no $3 for $1 $2" >&2
    return 1
  }
}
llvm_release=$(tool LINUX llvm RELEASE)
llvm_package=$(tool LINUX llvm PACKAGE)
llvm_key=$(tool LINUX llvm SIGNED)
llvm=${llvm_release%%.*}
image=$(tool LINUX image RELEASE)
ubuntu=${image#ubuntu:}
ubuntu=${ubuntu%%@*}
cmake=$(tool ALL cmake RELEASE)
cmake_oldest=$(tool ALL cmake FLOOR)
cmake_sha256=$(tool ALL cmake "SHA256 linux-x64")
ninja=$(tool ALL ninja RELEASE)
ninja_oldest=$(tool ALL ninja FLOOR)
ninja_sha256=$(tool ALL ninja "SHA256 linux-x64")
ccache_oldest=$(tool ALL ccache FLOOR)
CCACHE_VERSION=$(tool ALL ccache RELEASE)
CCACHE_SHA256=$(tool ALL ccache "SHA256 linux-x64")

client=0
for arg in "$@"; do
  case "$arg" in
    --client) client=1 ;;
    *) echo "toolchain.sh: unknown option $arg" >&2; exit 2 ;;
  esac
done

. /etc/os-release
if ! command -v apt-get > /dev/null; then
  echo "toolchain.sh: ${PRETTY_NAME:?} has no apt. Install LLVM ${llvm_release%%.*} with libc++, CMake, Ninja and Python 3 from" \
    "its own packages: a build takes them when they are new enough, and scfa health says so" >&2
  exit 1
fi
# The image's LLVM is one named build, so that each release is made with the same. Another system gets the newest of that
# LLVM which its archive has.
if [ "${ID:?}" == ubuntu ] && [ "${VERSION_ID:?}" == "$ubuntu" ]; then
  llvm_package="=$llvm_package"
else
  llvm_package=
fi

sudo=""
[ "$(id -u)" = 0 ] || sudo=sudo
export DEBIAN_FRONTEND=noninteractive
# GUARDED(safety): what is downloaded and then installed by root lies in a folder that only this user can write to.
#   Why: anyone may make a file or a folder in /tmp first, under a name that is always the same, and change it between
#     the check of its digest and the installation. That program then runs as root.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/LinuxRules.cpp fails for a name in /tmp.
downloads=$(mktemp -d)
trap 'rm -rf "$downloads"' EXIT

$sudo apt-get update
$sudo apt-get install -y --no-install-recommends \
  ca-certificates curl gnupg git make python3 binutils file xz-utils

# fetch <file> <url>: a server that refuses for the moment, or a connection that breaks, is asked again.
fetch() {
  curl --retry 5 --retry-all-errors -fsSL -o "$1" "$2"
}

fetch "$downloads/llvm.asc" https://apt.llvm.org/llvm-snapshot.gpg.key
keys=$(gpg --batch --with-colons --show-keys --with-fingerprint "$downloads/llvm.asc")
if ! grep -q "^fpr:::::::::${llvm_key}:" <<< "$keys"; then
  echo "toolchain.sh: apt.llvm.org's key is not the expected one (${llvm_key})" >&2
  exit 1
fi
gpg --batch --yes --dearmor -o "$downloads/apt-llvm.gpg" "$downloads/llvm.asc"
$sudo install -m 0644 "$downloads/apt-llvm.gpg" /usr/share/keyrings/apt-llvm.gpg
echo "deb [signed-by=/usr/share/keyrings/apt-llvm.gpg] http://apt.llvm.org/${VERSION_CODENAME:?}/ llvm-toolchain-${VERSION_CODENAME:?}-$llvm main" |
  $sudo tee "/etc/apt/sources.list.d/llvm-$llvm.list" > /dev/null
$sudo apt-get update
v="$llvm_package"
$sudo apt-get install -y --no-install-recommends \
  "clang-$llvm$v" "lld-$llvm$v" "llvm-$llvm$v" "libclang-rt-$llvm-dev$v" \
  "libc++-$llvm-dev$v" "libc++abi-$llvm-dev$v" "libunwind-$llvm-dev$v" \
  "libclang-common-$llvm-dev$v" "libclang-cpp$llvm$v" "libllvm$llvm$v" \
  "libc++1-$llvm$v" "libc++abi1-$llvm$v" "libunwind-$llvm$v"

# shellcheck disable=SC2312 # without a CMake there is no version, and sed has nothing to fail at
installed=$(cmake --version 2> /dev/null | sed -n '1s/^cmake version \([0-9.]*\).*/\1/p' || true)
if ! dpkg --compare-versions "${installed:-0}" ge "$cmake_oldest"; then
  fetch "$downloads/cmake.tar.gz" \
    "https://github.com/Kitware/CMake/releases/download/v${cmake}/cmake-${cmake}-linux-x86_64.tar.gz"
  echo "${cmake_sha256}  $downloads/cmake.tar.gz" | sha256sum -c -
  $sudo tar -xzf "$downloads/cmake.tar.gz" -C /opt
  for tool in cmake ctest cpack; do
    $sudo ln -sf "/opt/cmake-${cmake}-linux-x86_64/bin/$tool" "/usr/local/bin/$tool"
  done
fi

installed=$(ninja --version 2> /dev/null || true)
if ! dpkg --compare-versions "${installed:-0}" ge "$ninja_oldest"; then
  fetch "$downloads/ninja.zip" "https://github.com/ninja-build/ninja/releases/download/v${ninja}/ninja-linux.zip"
  echo "${ninja_sha256}  $downloads/ninja.zip" | sha256sum -c -
  (cd "$downloads" && cmake -E tar xf ninja.zip)
  $sudo install -m 0755 "$downloads/ninja" /usr/local/bin/ninja
fi

if [ "$client" = 1 ]; then
  $sudo apt-get install -y --no-install-recommends \
    pkg-config patchelf libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxfixes-dev \
    libxtst-dev libxkbcommon-dev libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev \
    libdrm-dev libgbm-dev libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev
  # shellcheck disable=SC2312 # without a ccache there is no version, and sed has nothing to fail at
  installed=$(ccache --version 2> /dev/null | sed -n '1s/^ccache version \([0-9.]*\).*/\1/p' || true)
  if ! dpkg --compare-versions "${installed:-0}" ge "$ccache_oldest"; then
    ccache="ccache-${CCACHE_VERSION}-linux-x86_64-musl-static"
    fetch "$downloads/ccache.tar.xz" \
      "https://github.com/ccache/ccache/releases/download/v${CCACHE_VERSION}/$ccache.tar.xz"
    echo "${CCACHE_SHA256}  $downloads/ccache.tar.xz" | sha256sum -c -
    tar -xJf "$downloads/ccache.tar.xz" -C "$downloads" "$ccache/ccache"
    $sudo install -m 0755 "$downloads/$ccache/ccache" /usr/local/bin/ccache
  fi
fi

"/usr/lib/llvm-$llvm/bin/clang" --version | head -n 1
getconf GNU_LIBC_VERSION
cmake --version | head -n 1
