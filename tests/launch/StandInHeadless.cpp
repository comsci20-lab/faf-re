// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Stands in for headless in ReplayToolTests.cpp and ReplayRunnerTests.cpp. It plays nothing and says that the recording
// was played to its end. With `limits` alone it says what the system lets it write, and whether the signal of that
// limit is ignored. With `differs` among its words it differs at beat 500 and goes on for a minute, with memory that
// takes a while to give back. With `dies` it ends at once and says nothing.
#include "moho/sim/SimChecksumMessage.h"
#include "platform/PlatformDefines.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#if SCFA_PLATFORM_POSIX
#include <csignal>
#include <sys/resource.h>
#endif

int main(
  int count,
  char** words
)
{
  if (count == 2 && std::string_view(words[1]) == "limits") {
#if SCFA_PLATFORM_POSIX
    rlimit limit{};
    getrlimit(RLIMIT_FSIZE, &limit);
    struct sigaction now{};
    sigaction(SIGXFSZ, nullptr, &now);
    std::printf(
      "%llu %s", static_cast<unsigned long long>(limit.rlim_cur), now.sa_handler == SIG_IGN ? "ignored" : "deadly"
    );
#else
    std::printf("no limit of the system");
#endif
    return 0;
  }
  for (int n = 1; n < count; ++n) {
    if (std::string_view(words[n]) == "dies") {
      return 3;
    }
    if (std::string_view(words[n]) == "waits") {
      std::this_thread::sleep_for(std::chrono::minutes(1));
      return 0;
    }
    if (std::string_view(words[n]) == "differs") {
      const std::vector<char> memory(256u << 20, 1);
      std::printf("[r1] ");
      std::printf(
        moho::kChecksumMismatchFormat, 500, std::string(32, 'a').c_str(), std::string(32, 'b').c_str(), "Somebody"
      );
      std::printf("\n");
      std::fflush(stdout);
      std::this_thread::sleep_for(std::chrono::minutes(1));
      return memory.back();
    }
  }
  std::printf("[r1] loaded in 0.1s\n[r1] GAME-ENDED beat 1000\n[r1] beats=1000 last-beat=1000 game-over=True\n");
  std::printf("[r1] VERDICT ended=True crash=False\n");
  return 0;
}
