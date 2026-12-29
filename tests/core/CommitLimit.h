// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A real refusal of memory for a test: the test process goes into a job object that lets it commit only a little more
// than it has. Windows only.
#pragma once

#include <windows.h>
#include <psapi.h>

#include <cstddef>

/** While it lives, the process may commit <spare> bytes more than at its start. */
class CommitLimit
{
public:
  explicit CommitLimit(
    const std::size_t spare
  )
    : mJob(::CreateJobObjectW(nullptr, nullptr))
  {
    CommitStack();
    PROCESS_MEMORY_COUNTERS_EX counters{};
    mHolds = mJob != nullptr && ::AssignProcessToJobObject(mJob, ::GetCurrentProcess()) &&
      ::GetProcessMemoryInfo(
               ::GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)
      ) &&
      Set(JOB_OBJECT_LIMIT_PROCESS_MEMORY, counters.PrivateUsage + spare);
  }

  ~CommitLimit()
  {
    if (mJob != nullptr) {
      (void)Set(0, 0);
      ::CloseHandle(mJob);
    }
  }

  CommitLimit(const CommitLimit&) = delete;
  CommitLimit& operator=(const CommitLimit&) = delete;

  [[nodiscard]] bool Holds() const
  {
    return mHolds;
  }

private:
  [[nodiscard]] bool Set(
    const DWORD flags,
    const std::size_t bytes
  ) const
  {
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
    info.BasicLimitInformation.LimitFlags = flags;
    info.ProcessMemoryLimit = bytes;
    return ::SetInformationJobObject(mJob, JobObjectExtendedLimitInformation, &info, sizeof(info)) != FALSE;
  }

  // A stack page is committed at its first use, and a C++ throw uses many: under the limit that would end the process.
  [[gnu::noinline]] static void CommitStack()
  {
    volatile char pages[256 * 1024];
    for (std::size_t offset = sizeof(pages); offset > 0; offset -= 4096) {
      pages[offset - 1] = 0;
    }
  }

  HANDLE mJob;
  bool mHolds = false;
};

/** The address space the process has reserved or committed. It allocates nothing. */
[[nodiscard]] inline std::size_t TakenAddressSpace()
{
  std::size_t taken = 0;
  const char* address = nullptr;
  MEMORY_BASIC_INFORMATION info{};
  while (::VirtualQuery(address, &info, sizeof(info)) == sizeof(info)) {
    if (info.State != MEM_FREE) {
      taken += info.RegionSize;
    }
    address = static_cast<const char*>(info.BaseAddress) + info.RegionSize;
  }
  return taken;
}
