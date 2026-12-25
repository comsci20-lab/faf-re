# The tools that the engine is built, checked and released with. A version stands here and nowhere else: the build, the
# commands, the workflows, the Android app and tools/linux/toolchain.sh take it from this file. docs/development/TOOLCHAINS.md says
# who reads which row, and how a version is raised.
#
# scfa_tool(<system, or ALL> <name> RELEASE <what the workflows download and a release is built with>
#   FLOOR <the oldest that a build of your own takes; every newer one is right, and nothing else stops a build>
#   NOFLOOR "<why no computer brings its own>"
#   NEWEST <where tool-updates.yml asks for the newest one each week>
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
