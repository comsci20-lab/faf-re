// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Added in our engine implementation: the checksum warning that headless and the replay tests read back must be the
// one the sim writes (issue #864: a reworded warning made every desynced replay pass).
#include "moho/sim/SimChecksumMessage.h"

#include <gtest/gtest.h>

#include <cstdio>
#include <string>
#include <string_view>

namespace
{
  std::string FormatMismatch(
    const int beat
  )
  {
    char text[256];
    std::snprintf(
      text,
      sizeof(text),
      moho::kChecksumMismatchFormat,
      beat,
      "0123456789abcdef0123456789abcdef",
      "fedcba9876543210fedcba9876543210",
      "Player One"
    );
    return text;
  }
} // namespace

TEST(
  SimChecksumMessage,
  ReadsBackWhatTheSimWrites
)
{
  int beat = -1;
  std::string_view md5;
  const std::string line = FormatMismatch(14435);
  ASSERT_TRUE(moho::ParseChecksumMismatch(line, &beat, &md5)) << line;
  EXPECT_EQ(beat, 14435);
  EXPECT_EQ(md5, "0123456789abcdef0123456789abcdef");
}

TEST(
  SimChecksumMessage,
  ReadsItInsideHeadlessOutputAndLogLines
)
{
  int beat = -1;
  const std::string desyncLine = "[resumeq] DESYNC-LINE " + FormatMismatch(0);
  EXPECT_TRUE(moho::ParseChecksumMismatch(desyncLine, &beat));
  EXPECT_EQ(beat, 0);
  const std::string logLine = "warning: " + FormatMismatch(3400) + "\r";
  EXPECT_TRUE(moho::ParseChecksumMismatch(logLine, &beat));
  EXPECT_EQ(beat, 3400);
}

TEST(
  SimChecksumMessage,
  IgnoresOtherLines
)
{
  EXPECT_FALSE(moho::ParseChecksumMismatch("Desync recorder: beat 300 mismatched with Player One; telemetry record"));
  EXPECT_FALSE(moho::ParseChecksumMismatch("A file whose checksum does not match: skipped"));
  EXPECT_FALSE(moho::ParseChecksumMismatch("Beat checksum does not match: x"));
  EXPECT_FALSE(moho::ParseChecksumMismatch(""));
}
