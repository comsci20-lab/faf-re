// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the answer of macOS to ProcessUsage.h.

#include "platform/ProcessUsage.h"

#include <cstddef>
#include <mach/mach.h>
#include <sys/resource.h>
#include <sys/sysctl.h>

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
    task_vm_info_data_t info{};
    mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
    if (::task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&info), &count) == KERN_SUCCESS) {
      usage.memory = info.phys_footprint;
    }
    return usage;
  }

  std::uint64_t MemoryOfTheComputer() noexcept
  {
    std::uint64_t bytes = 0;
    std::size_t size = sizeof(bytes);
    return ::sysctlbyname("hw.memsize", &bytes, &size, nullptr, 0) == 0 ? bytes : 0U;
  }
} // namespace platform::process
