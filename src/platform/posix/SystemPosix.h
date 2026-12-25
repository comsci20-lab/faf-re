// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "../PlatformDefines.h"

// Added in our engine implementation (macOS milestone, #269): the operating-system services
// the POSIX Win32 shim (platform/posix/Win32Shim.cpp) and the diagnostics need, with one body
// per system in platform/posix/SystemPosix.cpp: Linux reads /proc, macOS asks Mach and the
// BSD calls.

#if SCFA_PLATFORM_POSIX

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace platform::posix
{
  /// The calling thread's system-wide id (Linux's tid; macOS's 64-bit thread id, low half).
  [[nodiscard]] std::uint32_t CurrentThreadId() noexcept;

  /// Whether a thread of this process has the id CurrentThreadId() gave it.
  [[nodiscard]] bool ThreadExists(std::uint32_t threadId) noexcept;

  /// The process's arguments as /proc/self/cmdline holds them, each ended by '\0', into `out`;
  /// the bytes written. Uses no heap: the allocator asks for the command line while it starts.
  [[nodiscard]] std::size_t ReadArguments(char* out, std::size_t capacity) noexcept;

  /// The usable size of a malloc block.
  [[nodiscard]] std::size_t AllocationSize(const void* block) noexcept;

  /// The CPU masks GetProcessAffinityMask reports, one bit per CPU (the first 64).
  struct CpuMasks
  {
    std::uint64_t process = 0; ///< the CPUs the process may run on
    std::uint64_t system = 0;  ///< every online CPU

    friend bool operator==(const CpuMasks&, const CpuMasks&) = default;
  };

  /// The masks now; Linux reads the online CPUs at every call (#633).
  [[nodiscard]] CpuMasks CurrentCpuMasks() noexcept;

#if SCFA_PLATFORM_LINUX // the online CPUs come from a sysfs file
  /**
   * The masks from the process's recorded set and the online CPUs just read (nothing when they can't be read): every
   * online CPU, and the set's online ones, none when no CPU of the set is online, as for a set above CPU 63.
   */
  [[nodiscard]] CpuMasks ReportedCpuMasks(std::uint64_t recorded, std::optional<std::uint64_t> online) noexcept;

  /// The masks with the online CPUs read from `onlineList`, a file in the kernel's CPU list format; CurrentCpuMasks
  /// reads /sys/devices/system/cpu/online.
  [[nodiscard]] CpuMasks CpuMasksFromOnlineList(const char* onlineList) noexcept;
#endif

  /// The number of CPUs the process may run on now, those above CPU 63 included, which no mask holds; 0 when the
  /// system doesn't say.
  [[nodiscard]] unsigned ProcessCpuCount() noexcept;

  /**
   * Restricts the process to `mask` as Windows' SetProcessAffinityMask does: every thread gets it, one with a set of
   * its own too, and so does each thread started later. False when the system refused; the process then keeps its set.
   */
  [[nodiscard]] bool SetProcessCpuMask(std::uint64_t mask) noexcept;

  /**
   * Restricts the calling thread to `mask` and returns its previous mask (0 when refused). macOS has no CPU affinity:
   * the mask is recorded and reported back.
   */
  [[nodiscard]] std::uint64_t SetThreadCpuMask(std::uint64_t mask) noexcept;

#if SCFA_PLATFORM_LINUX // Linux keeps CPUs for each thread and rates their speed, macOS has neither
  /// The CPUs the calling thread may run on now.
  [[nodiscard]] std::uint64_t ThreadCpuMask() noexcept;

  /**
   * What TakeProcessCpus needs in a thread that the calling one starts now: 0 when SetThreadCpuMask gave the caller
   * CPUs of its own, else the number of times the process was given its CPUs.
   */
  [[nodiscard]] std::uint32_t CpusForNewThread() noexcept;

  /**
   * Called first in each new thread, with its creator's CpusForNewThread. Linux starts a thread with its creator's
   * CPUs, Windows with the process's. The thread takes the process's when SetThreadCpuMask gave its creator others,
   * or when SetProcessCpuMask began since and may have missed it. Else it keeps what it has: what `taskset -a` set, or
   * what SetThreadsCpuMasks gave its creator.
   */
  void TakeProcessCpus(std::uint32_t atCreation) noexcept;

  /// Gives every running thread of the process the mask `maskOf` has for its id, where SetProcessCpuMask gives them all
  /// the same. The process's set stays the one SetProcessCpuMask recorded.
  void SetThreadsCpuMasks(const std::function<std::uint64_t(std::uint32_t)>& maskOf);

  /// The kernel's rating of each CPU's speed, cpu0's first, the fastest 1024; empty where it rates none, as on a PC.
  /// `cpus` is the sysfs folder it is read from.
  [[nodiscard]] std::vector<unsigned> CpuSpeeds(const std::string& cpus = "/sys/devices/system/cpu");
#endif

  /// The logical CPUs of each physical core (SMT siblings share one), in CPU order.
  [[nodiscard]] std::vector<std::uint64_t> CoreCpuMasks();

  /// The logical CPUs of each NUMA node, indexed by node number; 0 for a number with no node (the
  /// numbers can have gaps). One node where the system has no NUMA.
  [[nodiscard]] std::vector<std::uint64_t> NumaNodeCpuMasks();

  /// The CPU the calling thread runs on, or 0 where the system doesn't say (macOS).
  [[nodiscard]] unsigned CurrentProcessorNumber() noexcept;

  struct MemoryRegion
  {
    std::uintptr_t begin = 0;
    std::uintptr_t end = 0;
    bool readable = false;
    bool writable = false;
    bool isPrivate = false;
  };

  /// The mapped region holding `address`; empty when nothing is mapped there.
  [[nodiscard]] std::optional<MemoryRegion> FindMemoryRegion(std::uintptr_t address) noexcept;

  /// Where the executable's image starts in memory (GetModuleHandle(nullptr)).
  [[nodiscard]] void* ExecutableImageBase() noexcept;

  /// The absolute path of the running executable, empty when unknown.
  [[nodiscard]] std::string ExecutablePath();

#if SCFA_PLATFORM_MACOS // Vulkan over Metal: macOS has no Vulkan of its own
  /**
   * @brief Loads the Vulkan library of this process and says which file it is. The first call chooses it.
   *
   * It is MoltenVK beside the executable, the whole Vulkan API with no loader in between. When that file is missing or
   * can't be loaded, it is a Vulkan loader, by its bare name: `dlopen` finds the Vulkan SDK's by the
   * `DYLD_LIBRARY_PATH` which the SDK's `setup-env.sh` sets.
   *
   * @return The path of the file, or the loader's bare name when there is none.
   *
   * @note Everything in the process that loads Vulkan takes this one. SDL makes a window's surface in the engine's
   * instance, and an instance of one library means nothing to another.
   */
  [[nodiscard]] const std::string& VulkanLibrary();
#endif

#if SCFA_PLATFORM_ANDROID // the client is a library in the app's process, whose executable is the app runtime's
  /**
   * The program's path ExecutablePath answers from now on: the client's entry (ClientMainPosix.cpp) sets the one
   * the app names, whose folder holds the engine's files as an install's does. Set before any other thread asks.
   */
  void SetExecutablePath(std::string path);
#endif

#if SCFA_PLATFORM_MACOS // NSFileManager's trashItem
  /**
   * @brief Moves the file or folder at `path` to the user's Trash, which Finder lists.
   *
   * @return where it is now (`path` when the system moved it and does not say where), or "" when the system refused, as
   *   on a disk without a Trash.
   * @see
   * [trashItem(at:resultingItemURL:)](https://developer.apple.com/documentation/foundation/filemanager/trashitem(at:resultingitemurl:))
   */
  [[nodiscard]] std::string MoveToSystemTrash(const std::string& path);
#endif

  /// The file system mount points, bind mounts included (Linux); empty when the system won't say.
  [[nodiscard]] std::vector<std::string> MountPoints();

  /// The process's environment, as `environ` (which macOS doesn't declare for executables) holds it,
  /// for posix_spawn.
  [[nodiscard]] char** Environment() noexcept;

  /**
   * Ends this process, without cleanup, once the process `parent` has exited, and at once when it already has or is not
   * this process's parent.
   */
  void ExitWithParent(int parent) noexcept;
} // namespace platform::posix

#endif
