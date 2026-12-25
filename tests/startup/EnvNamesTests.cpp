// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// platform/EnvNames.h: an environment switch is read as SCFA_<name>, and as FAF_<name>, its name before
// 2026-12-08, when only that is set.
#include <cstdlib>
#include <string>

#include <gtest/gtest.h>

#include "platform/EnvNames.h"
#include "platform/PlatformDefines.h"

namespace
{
  void Set(
    const char* const name,
    const char* const value
  )
  {
#if SCFA_PLATFORM_WINDOWS
    (void)::_putenv_s(name, value == nullptr ? "" : value);
#else
    if (value == nullptr) {
      (void)::unsetenv(name);
    } else {
      (void)::setenv(name, value, 1);
    }
#endif
  }

  std::string Read(
    const char* const name
  )
  {
    const char* const value = std::getenv(name);
    return value == nullptr ? std::string("(unset)") : std::string(value);
  }
} // namespace

TEST(
  EnvNames,
  TheNewNameWinsAndTheOldOneStillCounts
)
{
  Set("SCFA_ENV_NAMES_TEST", nullptr);
  Set("FAF_ENV_NAMES_TEST", nullptr);
  EXPECT_STREQ(SCFA_ENV("ENV_NAMES_TEST"), "SCFA_ENV_NAMES_TEST");
  EXPECT_EQ(Read(SCFA_ENV("ENV_NAMES_TEST")), "(unset)");

  Set("FAF_ENV_NAMES_TEST", "old");
  EXPECT_STREQ(SCFA_ENV("ENV_NAMES_TEST"), "FAF_ENV_NAMES_TEST");
  EXPECT_EQ(Read(SCFA_ENV("ENV_NAMES_TEST")), "old");

  Set("SCFA_ENV_NAMES_TEST", "new");
  EXPECT_STREQ(SCFA_ENV("ENV_NAMES_TEST"), "SCFA_ENV_NAMES_TEST");
  EXPECT_EQ(Read(SCFA_ENV("ENV_NAMES_TEST")), "new");

  Set("SCFA_ENV_NAMES_TEST", nullptr);
  Set("FAF_ENV_NAMES_TEST", nullptr);
}
