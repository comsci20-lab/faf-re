// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (#1313): a preferences file whose write failed never replaces the good one.

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

#include "../FailedWrite.h"
#include "scfa/core/containers/String.h"
#include "moho/misc/StartupHelpers.h"

namespace
{
  std::string ReadBytes(
    const std::filesystem::path& file
  )
  {
    std::ifstream in(file, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  }
} // namespace

TEST(
  PrefsSave,
  AFailedWriteKeepsTheOldFile
)
{
  const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
  const std::filesystem::path folder =
    std::filesystem::temp_directory_path() / ("scfa-prefs-save-" + std::to_string(stamp));
  std::filesystem::create_directories(folder);
  const std::filesystem::path file = folder / "Game.prefs";
  const std::filesystem::path written = folder / "Game.prefs.new";
  const std::string old = "-- the good file\n";
  std::ofstream(file, std::ios::binary) << old;

  moho::IUserPrefs* const prefs = moho::USER_GetPreferences();
  const fa::string path = scfa::STR_WideToUtf8(file.wstring().c_str());
  prefs->GetStr2()->assign(path, 0, fa::string::npos);
  prefs->SetInteger(fa::string("prefs_save_test"), 7); // short: it all stays in the stream's buffer until the close

  {
    const scfa::test::CRefusedWrites refused(written);
    moho::USER_SavePreferences();
  }
  EXPECT_EQ(ReadBytes(file), old);
  EXPECT_FALSE(std::filesystem::exists(written));

  moho::USER_SavePreferences();
  EXPECT_NE(ReadBytes(file).find("prefs_save_test"), std::string::npos) << ReadBytes(file);
  EXPECT_FALSE(std::filesystem::exists(written));
  std::filesystem::remove_all(folder);
}
