// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the answer of the Linux kernel, Android's too, to ProcessUsage.h.

#include "platform/ProcessUsage.h"

#include <cstdio>
#include <sys/resource.h>
#include <unistd.h>

namespace platform::process
{
  Usage ReadUsage() noexcept
  {
    Usage usage;
    rusage spent{};
    if (::getrusage(RUSAGE_SELF, &spent) == 0) {
      const auto seconds = [](const timeval& time) {
        return static_cast<double>(time.tv_sec) + static_cast<double>(time.tv_usec) / 1e6;
      };
      usage.cpuSeconds = seconds(spent.ru_utime) + seconds(spent.ru_stime);
    }
    // The second number is the resident set in pages: https://man7.org/linux/man-pages/man5/proc_pid_statm.5.html
    if (std::FILE* const file = std::fopen("/proc/self/statm", "r"); file != nullptr) {
      unsigned long long size = 0;
      unsigned long long resident = 0;
      if (std::fscanf(file, "%llu %llu", &size, &resident) == 2) {
        usage.memory = resident * static_cast<std::uint64_t>(::sysconf(_SC_PAGESIZE));
      }
      std::fclose(file);
    }
    return usage;
  }

  std::uint64_t MemoryOfTheComputer() noexcept
  {
    const long pages = ::sysconf(_SC_PHYS_PAGES);
    const long page = ::sysconf(_SC_PAGESIZE);
    return pages > 0 && page > 0 ? static_cast<std::uint64_t>(pages) * static_cast<std::uint64_t>(page) : 0U;
  }
} // namespace platform::process
