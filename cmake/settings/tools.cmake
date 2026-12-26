# The tools, libraries and images that the engine is built, checked, released and served with. A version stands here and
# nowhere else: the build, the commands, the workflows, the Android app and the scripts take it from this file.
# docs/development/TOOLCHAINS.md says who reads which row, and how a version is raised.
#
# The rows: tools first, then the libraries (scfa_library), then the images of the servers (scfa_image).
#
# scfa_tool(<system, or ALL> <name> RELEASE <what the workflows download and a release is built with>
#   FLOOR <the oldest that a build of your own takes; every newer one is right, and nothing else stops a build>
#   NOFLOOR "<why no computer brings its own>"
#   NEWEST <where tool-updates.yml asks for the newest one each week: cmake/ScfaToolUpdates.cmake has the kinds>
#   HELD "<why RELEASE is not the newest one, or why nobody asks>"
#   SHA256 <the platform, or pypi-<platform> for a package of Python> <the digest of what is downloaded>
#   SIGNED <the fingerprint of the key that signs what is downloaded, in place of a digest>
#   UNCHECKED "<why there is neither: what is it that nobody here can compare>")
#
# Each row has a digest (an image has it in RELEASE), SIGNED or UNCHECKED.
# scfa_workflow_writes, at the end, is for the tests alone.
#
# This form is also read as text, a line at a time: a workflow must not run the file of somebody's commit, and Gradle and
# a computer without CMake cannot. So RELEASE stands in the first line of a row, and each other word begins its own line.

# ---- What decides the simulation's bits ----
# A release has one for all players of a system. Raising it is a pull request of its own, with recorded games.

scfa_tool(WINDOWS llvm RELEASE 22.1.7
  # no older one has built it yet
  FLOOR 22.1.7
  NEWEST github:llvm/llvm-project
  HELD "a newer clang-cl compiles the simulation anew: raised alone, with recorded games on x64 and x86"
  SHA256 windows-x64 e091fcf965ce589c83c0f7c5356b2fcf3e658a8ec990bfcf79cce4389a0d1eb3)

scfa_tool(LINUX llvm RELEASE 18.1.8
  # clang 17 refuses the setting volatile, and its library has no std::ranges::contains
  FLOOR 18.1.8
  NEWEST github:llvm/llvm-project
  HELD "a newer clang compiles the simulation anew: raised alone, with recorded games. The stored profile goes with it"
  # The one build of this release in https://apt.llvm.org/jammy/
  PACKAGE 1:18.1.8~++20240731024944+3b5b5c1ec4a3-1~exp1~20240731145000.144
  # The key of apt.llvm.org. apt takes the package in this version, and only from an archive with this signature.
  SIGNED 6084F3CF814B57C1CF12EFD515CF4D18AF4F7421)

# A program starts only where the C library is at least as new as the functions that it takes from it. This is the oldest
# one that the released game starts with, that of RHEL 9; Ubuntu 22.04, Mint 21 and Debian 12 have newer ones
# (https://github.com/Draiget/scfa-re/issues/394). tools/release/linux/elf_glibc_versions.py stops a build and a package
# that need a newer one.
scfa_tool(LINUX oldest-glibc RELEASE 2.34
  NOFLOOR "the players' computers have it"
  HELD "the oldest system that the players' computers have decides it"
  UNCHECKED "a version that players have, not a program")
# The image that the game is built in brings a glibc that near to it.
scfa_tool(LINUX image RELEASE ubuntu:22.04@sha256:076e7bf82319619f28dd0aa9c02ab34b055ad37100395b4f49a2ffba04fb5e11
  NOFLOOR "Docker fetches this image by its digest"
  HELD "the oldest system that the players' computers have decides it, not the newest image")
scfa_tool(LINUX glibc RELEASE 2.35
  # no older one has built it yet
  FLOOR 2.35
  HELD "the image brings it"
  UNCHECKED "it is a part of LINUX image, which has its digest")

scfa_tool(ANDROID ndk RELEASE 29.0.14206865
  # NDK 27 runs the start code of the files in another order; 28 has not built it yet
  FLOOR 29.0.14206865
  NEWEST ndk
  HELD "a newer clang compiles the simulation anew: raised alone, with recorded games on x64 and ARM64"
  # android-ndk-<release>-linux.zip, which .github/actions/android-build fetches
  SHA256 linux-x64 4abbbcdc842f3d4879206e9695d52709603e52dd68d3c1fff04b3b5e7a308ecf)

# Until Xcode 26.3 it was 17.0.0, which no Xcode has that Apple supports on macOS 27
# (https://github.com/Draiget/scfa-re/issues/827). No game for macOS had been released with it. The Xcode is
# the newest one of the computer that has this clang (cmake/ScfaXcode.cmake).
scfa_tool(MACOS clang RELEASE 21.0.0
  # 21.0.0 comes with Xcode 26.4, 17.0.0 with 26.0 to 26.3, the last ones for macOS 15
  FLOOR 17.0.0
  NEWEST apple-clang
  UNCHECKED "it comes with Xcode, which Apple signs; configure compares the version")

# ---- What only does the work ----
# Newer ones give the same game, so these are the newest, and FLOOR is what a build really needs.

scfa_tool(ALL cmake RELEASE 4.5.2
  FLOOR 3.25
  NEWEST github:Kitware/CMake
  SHA256 linux-x64 0a00a79ae6bf9f829d9b88a9b1a770db7a5d6fc188cc18cdec698916ec9c257a)
scfa_tool(ALL ninja RELEASE 1.13.2
  FLOOR 1.10.2
  NEWEST github:ninja-build/ninja
  SHA256 linux-x64 5749cbc4e668273514150a80e387a957f933c6ed3f5f11e03fb30955e2bbead6
  SHA256 pypi-linux-x64 65a24341b5ac09fcadcc37082660be40a94174e51a937fabf6e2cae26225fa2c
  SHA256 pypi-macos-arm64 fd82e26c0706ad4ab88e5fdd26f3fab0a987a90f810160f6c322e752c6af298b
  SHA256 pypi-windows-x64 1293f4078278b70d0ee4b6cc8f3a9e030656c9b2f59909970343c4fe76070118)
# An older ccache ignores a setting that it does not know, and says nothing. Before FLOOR is lowered, its source has to
# show that it knows all that cmake/ScfaCompilerCache.cmake, cmake/ScfaCompile.sh and cmake/ScfaCompile.h set.
scfa_tool(ALL ccache RELEASE 4.14.4
  FLOOR 4.14
  NEWEST github:ccache/ccache
  SHA256 linux-x64 fd8e69ccb112308b60e4d2af96dab4f862f92118d115a10510bd6bfd8f52285b
  SHA256 windows-x64 e3084bd3660319dd27d561edb95e33a926b11ca1617985ea50ed8a2ec24fe80e)
scfa_tool(ALL python RELEASE 3.15
  FLOOR 3.9
  NEWEST python
  # The computers of GitHub have it already, or actions/setup-python fetches GitHub's build and compares nothing. It only
  # runs scripts: what draws the pictures is pillow and numpy, which have digests.
  UNCHECKED "setup-python takes no digest, and a computer of GitHub has its Python before the job begins")
# These two draw the pictures of the interface (tools/ui-textures), so they decide the bytes of scfa-ui.nx2.
scfa_tool(ALL pillow RELEASE 13.0.0
  FLOOR 10.4.0
  NEWEST pypi:pillow
  SHA256 pypi-linux-x64 8f36aa77f74b14a2103622b196402c71330e4e7cf4122ee45c854e9a01e0eecf
  SHA256 pypi-macos-arm64 04a63720f79e22fd54d897c233a68314c50ca0603360f54ce2bd5db8f0f43782
  SHA256 pypi-windows-x64 d4737f50d23ddd11d6685faacbb9252887dde0bc7997127757247983d74399d6)
scfa_tool(ALL numpy RELEASE 2.5.5
  FLOOR 1.26.4
  NEWEST pypi:numpy
  SHA256 pypi-linux-x64 9c3e1ac3cd5d3329f4d38709ff4c21f0621bbe8779c094d6de8ec8347246fcdc
  SHA256 pypi-macos-arm64 d0c7c0dfabdcb7cde080b7c9ef301c7533e90110198b39965141a903c7dddcf8
  SHA256 pypi-windows-x64 ae9cfe4e985139c5f2db69d4310de7348bd0abc02cfdc06991c4419065f6fdca)
# Each release formats some lines in another way, so `scfa format` and the workflow take the same one.
scfa_tool(ALL clang-format RELEASE 23.1.8
  NOFLOOR "scfa fetches this one by its digest, and asks for none of the computer's"
  NEWEST pypi:clang-format
  SHA256 pypi-linux-x64 c19d177badee30701cdfc7d943102a806bf8455bd5061efda2082f68752ef843
  SHA256 pypi-macos-arm64 d2cf4a9b154dbd47f7524b534e2886a1e4b51f098257aac90a6e859155f08e83
  SHA256 pypi-windows-x64 3d78c191de383c77c5e43d7405e15a2851220a1e2b99fb8626033612556d35f7)
scfa_tool(ALL actionlint RELEASE 1.7.12
  NOFLOOR "scfa fetches this one by its digest, and asks for none of the computer's"
  NEWEST github:rhysd/actionlint
  SHA256 linux-arm64 325e971b6ba9bfa504672e29be93c24981eeb1c07576d730e9f7c8805afff0c6
  SHA256 linux-x64 8aca8db96f1b94770f1b0d72b6dddcb1ebb8123cb3712530b08cc387b349a3d8
  SHA256 macos-arm64 aba9ced2dee8d27fecca3dc7feb1a7f9a52caefa1eb46f3271ea66b6e0e6953f
  SHA256 windows-arm64 cadcf7ea4efe3a68728893813643cebe1185e5b1d4be5b96245f65c9a4d5ea41
  SHA256 windows-x64 6e7241b51e6817ea6a047693d8e6fed13b31819c9a0dd6c5a726e1592d22f6e9)
scfa_tool(ALL yamlfmt RELEASE 0.21.0
  NOFLOOR "scfa fetches this one by its digest, and asks for none of the computer's"
  NEWEST github:google/yamlfmt
  SHA256 linux-arm64 5b2689c963b177271330c5ce8ca7396751107e5a826be46f03d2cb9b6f0c7784
  SHA256 linux-x64 1f300d9257b232bb3b541d7fb1b0e6b3c121bcbab381c86cd38cb8722be8a566
  SHA256 macos-arm64 4b417ecb94339d57e4c122ecc948c1a00fe328b5853266de9806e652a92858fa
  SHA256 windows-arm64 c1e64d1c72ca8986bc5b8c8edd4ec89f0627804e7e08f8de9f4b484cb5cad897
  SHA256 windows-x64 07f80ce5d741eb4b0a9380ac78a19c7cb5bd44e2a9a47a5a04839e3ba54dd463)
scfa_tool(ALL PSScriptAnalyzer RELEASE 1.25.0
  NOFLOOR "scfa fetches this one by its digest, and asks for none of the computer's"
  NEWEST github:PowerShell/PSScriptAnalyzer
  SHA256 any 14e634c828eb98efb9f40b2918ba90f139ed5eccdf663a2a747736d996995d60)
# For the tests of the game hosting, as the deployment has it.
scfa_tool(ALL redis RELEASE redis:7.4.12@sha256:19f8c410eb398a34e767a57c9fd37cb9fb6e8c7b34439db8e8b856d861c10669
  NOFLOOR "Docker fetches this image by its digest"
  HELD "the servers run this major release")

# ---- The systems of the players, and what the Android app is made for ----

# For Gradle and what else is written in Java. The computers of GitHub have it.
scfa_tool(ALL java RELEASE 17
  FLOOR 17
  HELD "the oldest one that the Android plugin of Gradle takes, and the level of the app's Java"
  UNCHECKED "a computer brings its own, and nothing here downloads one")
# What the app is compiled with, and the newest Android whose changes of behaviour it takes (compileSdk and targetSdk).
scfa_tool(ANDROID sdk RELEASE 35
  NOFLOOR "the Android plugin of Gradle fetches it"
  NEWEST android-sdk
  HELD "a newer target changes how the app behaves: raised alone, with the app looked at on a phone"
  UNCHECKED "the SDK manager of Google fetches it and compares its own list of digests")
# Android 13: its Vulkan loader is the first at 1.3, which the renderer asks for (CreateInstance in DeviceVulkan.cpp).
scfa_tool(ANDROID oldest-android RELEASE 33
  NOFLOOR "the players' phones have it"
  HELD "the oldest system that the players' phones have decides it"
  UNCHECKED "a version that players have, not a program")
# Android 8.0: the programs call no function of bionic that is newer. A higher level would let the code call the ones it
# goes without now (platform/posix/Backtrace.h, SystemPosix.cpp's thread affinity, remote/net/Handshake.cpp's random
# bytes).
scfa_tool(ANDROID oldest-bionic RELEASE 26
  NOFLOOR "the players' phones have it"
  HELD "the oldest functions of the system that the code is written for decide it"
  UNCHECKED "a version that players have, not a program")
scfa_tool(MACOS oldest-macos RELEASE 14.0
  NOFLOOR "the players' computers have it"
  HELD "the oldest libc++ of the system with all of C++23 that the engine uses (to_chars of floating point, format)"
  UNCHECKED "a version that players have, not a program")

# ---- The game whose replays the workflows play ----
# Inputs of a workflow cannot read a file, so the workflows write these too, and the tests compare them.

scfa_tool(ALL faf-game RELEASE 3841
  NOFLOOR "no program"
  HELD "faf-game-version.yml asks each day"
  UNCHECKED "a number of recorded games, not a program")
# tests/replay_sets keeps the hashes of calls that games of this version made.
scfa_tool(ALL faf-game-of-call-hashes RELEASE 3835
  NOFLOOR "no program"
  HELD "the stored hashes were recorded with it"
  UNCHECKED "a number of recorded games, not a program")

# ---- The computers of GitHub that the workflows run on ----
# GitHub chooses the computer and its image before it reads any file, so a workflow writes these itself, as it does with
# LINUX image and ALL redis. The tests hold each such copy to the row here (tests/launch/ToolRules.cpp).

# The headers and static libraries of the release builds. A build of your own takes the toolset of its prompt.
scfa_tool(WINDOWS msvc RELEASE 14.44
  NOFLOOR "the build takes the one of its prompt"
  HELD "the image of the row runner brings it"
  UNCHECKED "Microsoft's installer fetches it and compares its own digests")
scfa_tool(WINDOWS runner RELEASE windows-2022
  NOFLOOR "a computer of GitHub"
  NEWEST runner:windows
  # https://github.com/Draiget/scfa-re/actions/runs/41295222768
  HELD "windows-2025 has MSVC 14.51, whose static runtime imports a DLL that headless's import check refuses"
  UNCHECKED "GitHub starts its own computer by this name")
scfa_tool(LINUX runner RELEASE ubuntu-24.04
  NOFLOOR "a computer of GitHub"
  NEWEST runner:ubuntu
  HELD "the jobs name packages of this release: raised alone, with a run of each workflow"
  UNCHECKED "GitHub starts its own computer by this name")
scfa_tool(LINUX runner-arm64 RELEASE ubuntu-24.04-arm
  NOFLOOR "a computer of GitHub"
  NEWEST runner:ubuntu
  HELD "the jobs name packages of this release: raised alone, with a run of each workflow"
  UNCHECKED "GitHub starts its own computer by this name")
# For what needs only git and a script. GitHub raises it by itself.
scfa_tool(LINUX runner-any RELEASE ubuntu-latest
  NOFLOOR "a computer of GitHub"
  HELD "its name stays the same"
  UNCHECKED "GitHub starts its own computer by this name")
scfa_tool(MACOS runner RELEASE macos-26
  NOFLOOR "a computer of GitHub"
  NEWEST runner:macos
  UNCHECKED "GitHub starts its own computer by this name")

# ---- The libraries, and what else a build downloads ----
# scfa_library(<name> RELEASE <the release, or the commit where a project makes none>
#   NEWEST, HELD: as above. pin:<library>:<path> is the commit that this library's release names there
#   LICENSE "<its licence>"
#   FOR "<what it does here>"
#   PATCH <a file of dependencies/patches, without .patch; in the order of the lines>
#   URL <address; <release> stands for the release, <short> for the first 8 digits of a commit>
#   MIRROR <another address of the same file>
#   FOLDER <the one that the archive has inside, without it none>
#   FILE <its name in the cache, without it the one in the address>
#   SHA256 any <digest>
#   SUBMODULE <its folder>   COMMIT <the one that git has for it>, in place of an address and a digest)
#
# cmake/ScfaDependencies.cmake puts each into dependencies/<name>. One that comes as several downloads has the folder's
# name as the first word of URL, FOLDER, FILE and SHA256. The last ones in the list have readers of their own.

scfa_library(SDL3 RELEASE 3.4.18
  NEWEST github:libsdl-org/SDL
  LICENSE "zlib"
  FOR "the client's window, input, clipboard, dialogs and the renderer of the developer windows, on every system"
  PATCH sdl3_scfa_clipboard_window
  PATCH sdl3_scfa_android_background
  PATCH sdl3_scfa_leave_own_mode
  URL https://github.com/libsdl-org/SDL/releases/download/release-<release>/SDL3-<release>.tar.gz
  FOLDER SDL3-<release>
  SHA256 any 9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3)
scfa_library(imgui RELEASE 1.92.4-docking
  NEWEST github:ocornut/imgui
  LICENSE "MIT"
  FOR "the panels of the map editor and the developer windows. The docking branch"
  URL https://github.com/ocornut/imgui/archive/refs/tags/v<release>.tar.gz
  FOLDER imgui-<release>
  FILE imgui-v<release>.tar.gz
  SHA256 any c5e2053afc707c70385431ed85c500b108b521784a3f6a7a31ea17583aab89a2)
scfa_library(zlib RELEASE 1.2.3
  NEWEST github:madler/zlib
  HELD "the original game has this one: raised alone, with its archives and saves read and written"
  LICENSE "zlib"
  FOR "the game's archives and packed data"
  PATCH zlib_scfa_required
  SUBMODULE dependencies/zlib-1.2.3
  COMMIT abf180a067223611620dd97dd5681df7c7fa7c9b)
scfa_library(ffmpeg RELEASE 7.1.3
  NEWEST files:https://ffmpeg.org/releases/ffmpeg-
  HELD "decodes the movies on every system: raised alone, with each kind of movie looked at"
  LICENSE "LGPL-2.1-or-later"
  FOR "the movies, in place of CRI Sofdec and ADX. docs/graphics/SCFA_SFD_COMPATIBILITY.md has its configuration"
  SUBMODULE dependencies/ffmpeg
  COMMIT 8f9ea179334d8ff01292728b9704b7da1f712c5f)
scfa_library(FX11 RELEASE bec3b8fcd8849fcfe0125fbd1a62927e2ada99cc
  HELD "the last commit: Microsoft has closed the project"
  LICENSE "MIT"
  FOR "effects in Direct3D 11"
  SUBMODULE dependencies/FX11
  COMMIT bec3b8fcd8849fcfe0125fbd1a62927e2ada99cc)
scfa_library(vulkan RELEASE 1.4.304
  NEWEST tags:KhronosGroup/Vulkan-Headers:v
  LICENSE "Apache-2.0 or MIT"
  FOR "the headers of Vulkan"
  SUBMODULE dependencies/vulkan
  COMMIT d4a196d8c84e032d27f999adcea3075517c1c97f)
scfa_library(libplum RELEASE 0.6.0
  NEWEST github:paullouisageneau/libplum
  LICENSE "MPL-2.0"
  FOR "port mapping on the router (UPnP-IGD, NAT-PMP, PCP) for a game that the player hosts"
  PATCH libplum_scfa_permanent_lease
  URL https://github.com/paullouisageneau/libplum/archive/refs/tags/v<release>.tar.gz
  FOLDER libplum-<release>
  FILE libplum-<release>.tar.gz
  SHA256 any f8b2290f94b5b38ab26f5b07cb8204eb3af218adbf434a9f0a227e90d80a320c)
scfa_library(libjuice RELEASE 1.7.6
  NEWEST github:paullouisageneau/libjuice
  LICENSE "MPL-2.0"
  FOR "the ICE agent of src/netlink, and that of libdatachannel"
  PATCH libjuice_scfa_turn_release
  PATCH libjuice_scfa_consent_requests
  PATCH libjuice_scfa_prefer_direct
  PATCH libjuice_scfa_skip_private_relay_pairs
  URL https://github.com/paullouisageneau/libjuice/archive/refs/tags/v<release>.tar.gz
  FOLDER libjuice-<release>
  FILE libjuice-<release>.tar.gz
  SHA256 any eeff67ebd5c163e219d93dc1957ec0c60bf9d9e3df5fcf4e7560fdd71d4db062)
# It names libjuice too, and gets the row above: their public headers have to be the same.
scfa_library(libdatachannel RELEASE 0.24.6
  NEWEST github:paullouisageneau/libdatachannel
  LICENSE "MPL-2.0"
  FOR "the data channels of WebRTC, without media and WebSocket"
  PATCH libdatachannel_scfa_algorithm_include
  URL https://github.com/paullouisageneau/libdatachannel/archive/refs/tags/v<release>.tar.gz
  FOLDER libdatachannel-<release>
  FILE libdatachannel-<release>.tar.gz
  SHA256 any 22a66aebebd8dae561d8e5181da96f2fcc203e067c5b2186c07b39af913464c0)
scfa_library(usrsctp RELEASE fec583d54493f879d2ae44a743423bf8a04371ab
  NEWEST pin:libdatachannel:deps/usrsctp
  LICENSE "BSD-3-Clause"
  FOR "SCTP for libdatachannel, without sockets of its own"
  URL https://github.com/sctplab/usrsctp/archive/<release>.tar.gz
  FOLDER usrsctp-<release>
  FILE usrsctp-<short>.tar.gz
  SHA256 any e5c114afe73c9a0ec419fab5f5b3f63f3ce57b09b90d06ea85e63dca8aed3e7c)
scfa_library(plog RELEASE 94899e0b926ac1b0f4750bfbd495167b4a6ae9ef
  NEWEST pin:libdatachannel:deps/plog
  LICENSE "MIT"
  FOR "the log of libdatachannel, headers only"
  URL https://github.com/SergiusTheBest/plog/archive/<release>.tar.gz
  FOLDER plog-<release>
  FILE plog-<short>.tar.gz
  SHA256 any 92a08bce559b5f28aa88d3fd9071567414b9f43a83fe2a05a6dd14f1da536072)
# 3.6 is the line with long support, and the one that libdatachannel is written for.
scfa_library(mbedtls RELEASE 3.6.7
  NEWEST github:Mbed-TLS/mbedtls@3.6
  LICENSE "Apache-2.0 or GPL-2.0-or-later, used under Apache-2.0"
  FOR "DTLS for libdatachannel, and TLS on Linux and Android"
  URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-<release>/mbedtls-<release>.tar.bz2
  FOLDER mbedtls-<release>
  SHA256 any a7e8bcbec0e6f761b4af24f25677626b35f762f68eef79c08677a363212d11f6)
scfa_library(monocypher RELEASE 4.0.2
  NEWEST github:LoupVaillant/Monocypher
  LICENSE "BSD-2-Clause or CC0-1.0"
  FOR "encrypts and signs the datagrams of the net channel (docs/network/NET_CHANNEL.md)"
  URL https://github.com/LoupVaillant/Monocypher/archive/refs/tags/<release>.tar.gz
  FOLDER Monocypher-<release>
  SHA256 any bc1ca30b1b2654e4e7daf2492c0d204200e55137f23fda6b7142fd7d523bd6b4)
# download.savannah.gnu.org does not always answer, so there are two more places.
scfa_library(freetype RELEASE 2.15.0
  NEWEST files:https://download.savannah.gnu.org/releases/freetype/freetype-
  LICENSE "FTL"
  FOR "reads the outlines of fonts, TrueType and CFF only"
  PATCH freetype_scfa_oom
  MIRROR https://download-mirror.savannah.gnu.org/releases/freetype/freetype-<release>.tar.gz
  MIRROR https://sourceforge.net/projects/freetype/files/freetype2/<release>/freetype-<release>.tar.gz/download
  URL https://download.savannah.gnu.org/releases/freetype/freetype-<release>.tar.gz
  FOLDER freetype-<release>
  SHA256 any 9186627467a616d9a9e3e574748ac0c45fa77398e6364edef3041a8ba8d92f64)
scfa_library(msdfgen RELEASE 1.13
  NEWEST github:Chlumsky/msdfgen
  LICENSE "MIT"
  FOR "draws the glyphs of the text from these outlines"
  URL https://github.com/Chlumsky/msdfgen/archive/refs/tags/v<release>.tar.gz
  FOLDER msdfgen-<release>
  FILE msdfgen-<release>.tar.gz
  SHA256 any 93cd1ad8918c1a78c5c96e82d4f4c77f0eb86c2e7e8579a0967e54196c4b7167)
scfa_library(lunasvg RELEASE 3.5.0
  NEWEST github:sammycage/lunasvg
  LICENSE "MIT, as the plutovg inside"
  FOR "draws the vector pictures of the interface"
  PATCH lunasvg_scfa_blur
  URL https://github.com/sammycage/lunasvg/archive/refs/tags/v<release>.tar.gz
  FOLDER lunasvg-<release>
  FILE lunasvg-<release>.tar.gz
  SHA256 any 1abf1472ee6c4d19797916e8cc3c2e4b628e0d81178ffac60bdb0d457e32c690)
scfa_library(meshoptimizer RELEASE 1.3
  NEWEST github:zeux/meshoptimizer
  LICENSE "MIT"
  FOR "makes the coarser triangles of a model (ren_MeshAutoLod)"
  URL https://github.com/zeux/meshoptimizer/archive/refs/tags/v<release>.tar.gz
  FOLDER meshoptimizer-<release>
  FILE meshoptimizer-<release>.tar.gz
  SHA256 any ca4f47d451201593904b9e3067fa54b65db94bc34ab5173864950862b748a145)
scfa_library(exo2 RELEASE 182060cd38adf3cde0d22add3f8009d30bd48cde
  NEWEST commit:NDISCOVER/Exo-2.0
  LICENSE "OFL-1.1"
  FOR "the face of the interface's labels and titles, packed with its OFL.txt into scfa-ui.nx2"
  URL https://github.com/NDISCOVER/Exo-2.0/archive/<release>.tar.gz
  FOLDER Exo-2.0-<release>
  FILE exo2-<short>.tar.gz
  SHA256 any d0204b85ea9d93f2cc382b79c9074dfe2d45091e74d893b3d8053a23dd2f63a5)
scfa_library(zstd RELEASE 1.5.7
  NEWEST github:facebook/zstd
  LICENSE "BSD-3-Clause"
  FOR "packs the save of a player who comes back"
  URL https://github.com/facebook/zstd/releases/download/v<release>/zstd-<release>.tar.gz
  FOLDER zstd-<release>
  SHA256 any eb33e51f49a15e023950cd7825ca74a4a2b43db8354825ac24fc1b7ee09e6fa3)
scfa_library(libarchive RELEASE 3.8.11
  NEWEST github:libarchive/libarchive
  LICENSE "BSD-2-Clause"
  FOR "Android: reads the zip, RAR, 7z or tar that the player imports the game's files from"
  URL https://github.com/libarchive/libarchive/releases/download/v<release>/libarchive-<release>.tar.gz
  FOLDER libarchive-<release>
  SHA256 any 900fe9fc7237c2b04f090f3c3648de8fe597525771f5035016537ce2d667d12b)
scfa_library(xz RELEASE 5.8.5
  NEWEST github:tukaani-project/xz
  LICENSE "0BSD"
  FOR "Android: the decoders of 7z and tar.xz for libarchive"
  URL https://github.com/tukaani-project/xz/releases/download/v<release>/xz-<release>.tar.gz
  FOLDER xz-<release>
  SHA256 any 7393bd41ebac79c9817547f27b599a55db5574978f5902453f5a9e6665fec789)
scfa_library(DirectXTex RELEASE may2026
  NEWEST github:microsoft/DirectXTex
  LICENSE "MIT"
  FOR "decodes textures where d3dx11_43.dll is missing, on the processor only"
  URL https://github.com/microsoft/DirectXTex/archive/refs/tags/<release>.tar.gz
  FOLDER DirectXTex-<release>
  FILE DirectXTex-<release>.tar.gz
  SHA256 any 204ae68a66fb15d87867d836efbac9ae5aa799ca2a1867024d96a8168fa3651f)
scfa_library(DirectXMath RELEASE jun2026
  NEWEST github:microsoft/DirectXMath
  LICENSE "MIT"
  FOR "the math of DirectXTex where there is no Windows SDK, headers only"
  URL https://github.com/microsoft/DirectXMath/archive/refs/tags/<release>.tar.gz
  FOLDER DirectXMath-<release>
  FILE DirectXMath-<release>.tar.gz
  SHA256 any cb46002679b16a25fd11d0a2a13f6a7c7bf9c51bf04258fb5485e5b839da8474)
scfa_library(DirectX-Headers RELEASE 1.619.5
  NEWEST github:microsoft/DirectX-Headers
  LICENSE "MIT"
  FOR "the numbers of DXGI's formats and the reflection of shaders where there is no Windows SDK, headers only"
  URL https://github.com/microsoft/DirectX-Headers/archive/refs/tags/v<release>.tar.gz
  FOLDER DirectX-Headers-<release>
  FILE DirectX-Headers-<release>.tar.gz
  SHA256 any 24a0b7d8079a2dbbc90753c0d8bc812040d052acce2302e69a97c5d873b313b8)
scfa_library(stb RELEASE 003501f6d7a8668ce8b6d875e34dd97ad0d5d5b5
  NEWEST commit:nothings/stb
  LICENSE "MIT or public domain"
  FOR "PNG, BMP and JPG where there is no WIC of Windows"
  URL https://github.com/nothings/stb/archive/<release>.tar.gz
  FOLDER stb-<release>
  FILE stb-<short>.tar.gz
  SHA256 any a6c31950b3bdf05eb92258768ba2a11bd44449490574b1aac67028452288c40d)
scfa_library(FAudio RELEASE 26.10
  NEWEST github:FNA-XNA/FAudio
  LICENSE "zlib"
  FOR "XACT3 and X3DAudio, the game's sound, outside Windows"
  PATCH faudio_scfa_instance_count
  URL https://github.com/FNA-XNA/FAudio/archive/refs/tags/<release>.tar.gz
  FOLDER FAudio-<release>
  FILE FAudio-<release>.tar.gz
  SHA256 any c508f297ec8d065b456b2d9d74bab89ffc84ac3afbcb428bd54e40f09f8b901e)
scfa_library(MoltenVK RELEASE 1.4.2
  NEWEST github:KhronosGroup/MoltenVK
  LICENSE "Apache-2.0"
  FOR "macOS: Vulkan over Metal, the project's own build"
  URL https://github.com/KhronosGroup/MoltenVK/releases/download/v<release>/MoltenVK-macos.tar
  FOLDER MoltenVK
  FILE MoltenVK-<release>-macos.tar
  SHA256 any f95765a6229cb7b915990a2890ce12ebe36a730b021545d3d52ae69ce4c4024e)
# All systems have the same release, so that a shader becomes the same SPIR-V. Windows and Linux take the builds of
# Microsoft, macOS and Android have none and compile the source, with the three commits below that this release names.
scfa_library(dxc RELEASE 1.9.2609
  NEWEST github:microsoft/DirectXShaderCompiler
  LICENSE "NCSA and MIT, Microsoft's own licence for its parts"
  FOR "compiles the shaders"
  URL dxc https://github.com/microsoft/DirectXShaderCompiler/releases/download/v<release>/dxc_2026_09_29.zip
  SHA256 dxc ad31b1fc8443175d204f77a611fdb3ef2ec42759bdc2f1167368de24a4a7e7f1
  URL dxc-linux https://github.com/microsoft/DirectXShaderCompiler/releases/download/v<release>/linux_dxc_2026_09_28.x86_x64.tar.gz
  SHA256 dxc-linux 96faadc7f5c282d2ffda49804beb4c3ee38127bc252b723234e3c5cdf7aa39a1
  URL dxc-source https://github.com/microsoft/DirectXShaderCompiler/archive/refs/tags/v<release>.tar.gz
  FOLDER dxc-source DirectXShaderCompiler-<release>
  FILE dxc-source DirectXShaderCompiler-<release>.tar.gz
  SHA256 dxc-source 05b8e9622f9b147156998e6aab38d71997ec8391038e7302c703e9ca2448dfed)
scfa_library(dxc-spirv-headers RELEASE 496543121ce6419f23d6fa5d7194ba66c36212d2
  NEWEST pin:dxc:external/SPIRV-Headers
  LICENSE "MIT"
  FOR "the headers of SPIR-V for dxc-source"
  URL https://github.com/KhronosGroup/SPIRV-Headers/archive/<release>.tar.gz
  FOLDER SPIRV-Headers-<release>
  FILE SPIRV-Headers-<short>.tar.gz
  SHA256 any a9bb9c48713245eacf97cc539b6f1d45405a92d8813f8b82e635f0a085ee9898)
scfa_library(dxc-spirv-tools RELEASE ef96ed763b43b59b33b31b362f09a02b729fa1c9
  NEWEST pin:dxc:external/SPIRV-Tools
  LICENSE "Apache-2.0"
  FOR "checks and optimizes SPIR-V for dxc-source"
  URL https://github.com/KhronosGroup/SPIRV-Tools/archive/<release>.tar.gz
  FOLDER SPIRV-Tools-<release>
  FILE SPIRV-Tools-<short>.tar.gz
  SHA256 any 82c62146083fd558735a3171cf97cfc47903ca7d368482e87f94bd44883c0f00)
scfa_library(dxc-directx-headers RELEASE 980971e835876dc0cde415e8f9bc646e64667bf7
  NEWEST pin:dxc:external/DirectX-Headers
  LICENSE "MIT"
  FOR "the headers of Direct3D for dxc-source"
  URL https://github.com/microsoft/DirectX-Headers/archive/<release>.tar.gz
  FOLDER DirectX-Headers-<release>
  FILE DirectX-Headers-<short>.tar.gz
  SHA256 any b5a4b6d8806ff7f29f19879f83d015dbe8740676d4ca0b48647a789cc7773c4e)
# An installed one is taken first. SHA256 contents: of the Include and Lib folders that come out of the installer.
scfa_library(dxsdk RELEASE jun10
  HELD "the last one: Microsoft has ended it"
  LICENSE "Microsoft's, which forbids to pass it on. LEGAL.md has the permission to link it"
  FOR "Windows: D3DX9, XACT3 and X3DAudio"
  URL https://download.microsoft.com/download/A/E/7/AE743F1F-632B-4809-87A9-AA1BB3458E31/DXSDK_Jun10.exe
  SHA256 any 705271dc83bfee54d9b94e028426e288d5f070784b7446d164f48ecfbb2a02cb
  SHA256 contents f89eaea8edc4572e4caf3285f82ebc7f7fbe352d640eea0cb20ff9a9adb30e96)
scfa_library(googletest RELEASE 1.18.0
  NEWEST github:google/googletest
  LICENSE "BSD-3-Clause"
  FOR "the tests, without gmock"
  URL https://github.com/google/googletest/archive/refs/tags/v<release>.tar.gz
  FOLDER googletest-<release>
  FILE googletest-<release>.tar.gz
  SHA256 any 6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5)
# Both parts speak the protocol of one release, so they go up together.
scfa_library(tracy RELEASE 0.15.1
  NEWEST github:wolfpld/tracy
  LICENSE "BSD-3-Clause"
  FOR "SCFA_ENABLE_TRACY: tracy is the part in the game, tracy-profiler the Windows program that run_tracy.bat starts"
  URL tracy https://github.com/wolfpld/tracy/archive/refs/tags/v<release>.tar.gz
  FOLDER tracy tracy-<release>
  FILE tracy tracy-<release>.tar.gz
  SHA256 tracy a76f40ad734dcbf1f0fcb9b010b20be7aa61799ccd1f0cfd9204d741055625a4
  URL tracy-profiler https://github.com/wolfpld/tracy/releases/download/v<release>/windows-<release>.zip
  FILE tracy-profiler tracy-profiler-<release>.zip
  SHA256 tracy-profiler 1fd17683dc6b3abe9fab5c61fb9a65d1b752ba642eab4c47fa4096bac9ef6443)
# cmake/ScfaFafUidKey.cmake reads a key out of this program, at a place that belongs to this release.
scfa_library(faf-uid RELEASE 4.0.7
  NEWEST github:FAForever/uid
  LICENSE "GPL-3.0"
  FOR "FAF's public key for the sign-in"
  URL https://github.com/FAForever/uid/releases/download/v<release>/faf-uid.exe
  FILE faf-uid-v<release>.exe
  SHA256 any b9ceaa71dad26c0eb8472c63d4dd27ab7328ffd941407c78d7bfddd90933c337)
# FAF's map generator is a Java program, and Android has no Java. FoldCraftLauncher builds it, and keeps the files in its
# repository.
scfa_library(map-java RELEASE 599cf8df6e7e23f029e9d038fded0d25765aca42
  NEWEST commit:FCL-Team/FoldCraftLauncher:FCL/src/main/jreAssets/app_runtime/java/jre25
  LICENSE "GPL-2.0 with Classpath exception"
  FOR "Android: runs the map generator (android/map_java.py)"
  URL universal https://raw.githubusercontent.com/FCL-Team/FoldCraftLauncher/<release>/FCL/src/main/jreAssets/app_runtime/java/jre25/universal.tar.xz
  SHA256 universal 812ba03f24873b4ca566f6dfda611e3133088188f96efc9d4b49d7f63ede5b0a
  URL bin-arm64 https://raw.githubusercontent.com/FCL-Team/FoldCraftLauncher/<release>/FCL/src/main/jreAssets/app_runtime/java/jre25/bin-arm64.tar.xz
  SHA256 bin-arm64 b2b4355226ce51c9e2328c5e5329bf45765410a1fd8f97fb3ba7b716680cabda
  URL bin-x86_64 https://raw.githubusercontent.com/FCL-Team/FoldCraftLauncher/<release>/FCL/src/main/jreAssets/app_runtime/java/jre25/bin-x86_64.tar.xz
  SHA256 bin-x86_64 ca55e166844cd307a390be3d1ba03db2fedc4da43c16a7797d9089f88f807855)
# The browser of whoever reads the website fetches it (tools/docs/website.py).
scfa_library(mermaid RELEASE 13.0.0
  NEWEST npm:mermaid
  LICENSE "MIT"
  FOR "draws the diagrams of the documents on the website"
  URL https://cdn.jsdelivr.net/npm/mermaid@<release>/dist/mermaid.min.js
  SHA256 any bf855332d909c8a5ec994c173e012110dea009ff1fc5d562cd736a76d4971bc5)
# The jars of the client's own JavaFX, which the adapter's log needs (tools/netcompare/Dockerfile).
scfa_library(netlab-javafx RELEASE 25
  HELD "the one that FAF's client brings"
  LICENSE "GPL-2.0 with Classpath exception"
  FOR "the network lab: a part of FAF's ICE adapter"
  URL javafx-base https://repo1.maven.org/maven2/org/openjfx/javafx-base/<release>/javafx-base-<release>-linux.jar
  SHA256 javafx-base 32425946bb8b8db0717cfa2fb2e00e21cd489f35b9662b6faca18b615a4a9669
  URL javafx-graphics https://repo1.maven.org/maven2/org/openjfx/javafx-graphics/<release>/javafx-graphics-<release>-linux.jar
  SHA256 javafx-graphics 3e518bc17ee558559a2ac58a5f7fd452615108d9d5088f65b13bee9399c3722b
  URL javafx-controls https://repo1.maven.org/maven2/org/openjfx/javafx-controls/<release>/javafx-controls-<release>-linux.jar
  SHA256 javafx-controls 37355e4d91c67e88fd9815f601e6ac5b55ddde9f5e9b93fc8f4aa04577e691d3
  URL javafx-fxml https://repo1.maven.org/maven2/org/openjfx/javafx-fxml/<release>/javafx-fxml-<release>-linux.jar
  SHA256 javafx-fxml 394ae32f64c122c14fbd10ef49bdde7dbb05569b7ab8e7f9f170c81924b95a2b)

# ---- The images of the servers ----
# scfa_image(<name> RELEASE <image>:<tag>@<digest>
#   NEWEST, HELD: as above. tool-updates.yml also asks whether the tag has another digest by now, as after a cure of a hole
#   FOR "<what runs in it>")
#
# Docker, Compose and Kubernetes read no other file, so each FROM and `image:` in tools is a copy, which a test compares
# with the row (tests/launch/VersionRules.cpp).

# The `go` line of tools/go.mod is a copy too. A Go that is older fetches this one by itself.
scfa_image(go RELEASE golang:1.27.5-alpine@sha256:8a75a689dd0c842764e6df05ff6d8a06fd2c2824f3668352f747bef28e6b39fa
  NEWEST go
  FOR "builds the programs of tools/cmd")
scfa_image(distroless RELEASE gcr.io/distroless/static-debian13:nonroot@sha256:8ce6dd87e9823c5b48dcfb2c8604714ccb351ce59607327bcc4957448da279b5
  NEWEST debian
  FOR "mpemu-server (tools/deploy): nothing but the program")
scfa_image(server RELEASE ubuntu:24.04@sha256:fe81560990fae86dc4743202b2cb4d3df98d0bcf949173cecef15ce1127ef852
  NEWEST ubuntu-lts
  HELD "the server plays the simulation with the C library of this image: raised alone, with recorded games in it"
  FOR "the dedicated server (tools/server-image)")
scfa_image(alpine RELEASE alpine:3.25.1@sha256:deacde40308b959536d03736c06b3d40e090189155a25fe244ec5c606cf9dc2e
  NEWEST docker:library/alpine
  FOR "desync-diff in Kubernetes (tools/desync-server)")
scfa_image(otel-collector RELEASE otel/opentelemetry-collector-contrib:0.167.0@sha256:f563e1c93442c64c14b6922c9ec92ef611b74af509987e17014e685d64f2b8d0
  NEWEST github:open-telemetry/opentelemetry-collector-releases
  FOR "receives the records of a desync (tools/desync-server)")
# Without a number behind 25 its tag follows the cures of that Java, which tool-updates.yml sees by the digest.
scfa_image(netlab-java RELEASE eclipse-temurin:25-jre-jammy@sha256:61902da0fe68cdaaf5f17c467b2caefad3fe5c82c8de7bc5a994b6d3cb32c9d0
  HELD "the Java that FAF's ICE adapter is made for"
  FOR "the network lab (tools/netcompare)")

# ---- What a workflow writes itself ----
# scfa_workflow_writes(<workflow, or ANY> "<the text in its line>" "<why it cannot come from here>")

scfa_workflow_writes(ANY "install -y --no-install-recommends git ca-certificates zstd"
  "a container has neither git for the checkout nor zstd for the caches, and before the checkout there is no file")
scfa_workflow_writes(command "brew install fish"
  "it types the command in this shell, whichever version people have, and nothing is built with it")
scfa_workflow_writes(command "apt-get install -y fish zsh"
  "it types the command in these shells, whichever version people have, and nothing is built with them")
scfa_workflow_writes(asan "container: ubuntu:"
  "it seldom builds another commit than its own, and a job in front that reads the image would delay each run")
scfa_workflow_writes(replay-check "-DSCFA_CALL_HASH_BUILD=ON"
  "it also builds commits from before a preset that has it")
