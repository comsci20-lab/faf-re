// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The performance panel in the languages of the interface (src/moho/render/PerformanceWords.h, issue #1223).

#include <algorithm>
#include <fstream>
#include <iterator>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "moho/render/PerformanceReading.h"

namespace
{
  using namespace moho::perfpanel;

  std::vector<Word> All()
  {
    std::vector<Word> all(Labels().begin(), Labels().end());
    all.insert(all.end(), OtherWords().begin(), OtherWords().end());
    return all;
  }

  /** The room a text takes, in letters: one of Chinese or Korean is as wide as two. */
  std::size_t WidthOf(
    const std::string& text
  )
  {
    std::size_t width = 0;
    for (const char c : text) {
      const auto byte = static_cast<unsigned char>(c);
      width += (byte & 0xC0u) == 0x80u ? 0U : byte >= 0xE3u ? 2U : 1U;
    }
    return width;
  }

  std::multiset<std::string> PlacesOf(
    const std::string& text
  )
  {
    static const std::regex place(R"(\{\d\})");
    std::multiset<std::string> places;
    for (std::sregex_iterator at(text.begin(), text.end(), place), end; at != end; ++at) {
      places.insert(at->str());
    }
    return places;
  }

  TEST(
    PerformanceWords,
    EachTextIsThereInEachLanguageWithItsNumbers
  )
  {
    std::set<std::string> known;
    for (const Word& word : All()) {
      EXPECT_TRUE(known.insert(word.english).second) << word.english << " is there twice";
      for (std::size_t index = 0; index < kLanguages.size(); ++index) {
        ASSERT_NE(word.texts[index], nullptr) << word.english << ": " << kLanguages[index];
        EXPECT_STRNE(word.texts[index], "") << word.english << ": " << kLanguages[index];
        EXPECT_EQ(PlacesOf(word.texts[index]), PlacesOf(word.english)) << word.texts[index];
      }
    }
  }

  // A text the code asks for without a row in the table would stay English in every language.
  TEST(
    PerformanceWords,
    EachTextOfTheRowsIsInTheTable
  )
  {
    std::ifstream file(std::string(SCFA_SOURCE_DIR) + "/src/moho/render/PerformanceReading.cpp", std::ios::binary);
    ASSERT_TRUE(file.good());
    const std::string whole{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    const std::string code = std::regex_replace(whole, std::regex("//[^\n]*"), ""); // a comment may quote a text
    std::set<std::string> known{"FPS", "CPU", "GPU", "RAM", "VRAM", "ms", "MB", "kB/s", "-", ""};
    for (const Word& word : All()) {
      known.insert(word.english);
    }
    // A text with a word in it: two letters side by side, and no format of printf nor an include.
    static const std::regex text(R"re("((?:[^"\\\n]|\\.)*)")re");
    static const std::regex word("[A-Za-z]{2}");
    static const std::regex other(R"(^[a-z0-9/]+\.h$|%[.0-9]*[a-z]|^moho/|^ ms$)", std::regex::icase);
    std::size_t asked = 0;
    for (std::sregex_iterator at(code.begin(), code.end(), text), end; at != end; ++at) {
      const std::string found = (*at)[1];
      if (std::regex_search(found, word) && !std::regex_search(found, other)) {
        EXPECT_TRUE(known.contains(found)) << found;
        ++asked;
      }
    }
    EXPECT_GT(asked, 80U) << "the search found hardly any text: it no longer fits the code";
  }

  // The first column is as wide as the widest label, and the panel may take a quarter of the screen's width.
  TEST(
    PerformanceWords,
    NoLanguageMakesTheColumnsWider
  )
  {
    for (const Word& label : Labels()) {
      for (const char* const text : label.texts) {
        EXPECT_LE(WidthOf(text), 17U) << text;
      }
    }
    for (const Word& word : OtherWords()) {
      for (const char* const text : word.texts) {
        EXPECT_LE(WidthOf(text), 40U) << text;
      }
    }
  }

  TEST(
    PerformanceWords,
    TheRowsAreInTheLanguageAndTheNumbersStay
  )
  {
    Reading reading;
    reading.fps = 50.0;
    reading.frameMs = 20.0;
    reading.limit = Limit::FrameLimit;
    reading.frameLimit = 50.0;
    reading.cpuShare = 0.5;
    reading.cpuCores = 4.0;
    reading.cores = 8;
    const std::vector<Row> english = BuildRows(reading);
    const std::vector<Row> german = BuildRows(reading, Page::Overview, Words("DE"));
    ASSERT_EQ(english.size(), german.size());
    const auto find = [](const std::vector<Row>& rows, const std::string& label) {
      const auto row = std::ranges::find(rows, label, &Row::label);
      return row == rows.end() ? Row{} : *row;
    };
    EXPECT_EQ(find(english, "Limited by").words, "Frame rate limit");
    EXPECT_EQ(find(german, "Grenze").words, "Bildratenbegrenzung");
    EXPECT_EQ(find(german, "Grund").words, "Auf 50 FPS gesetzt");
    EXPECT_EQ(find(german, "CPU").whole, "4.0 / 8 Kerne");
    EXPECT_EQ(find(german, "FPS").number, find(english, "FPS").number);
    const std::vector<Pair> small = BuildCompact(reading, Words("de"));
    EXPECT_EQ(small.back().left.label, "Grenze");
    EXPECT_EQ(small.back().left.number, "FPS-Limit");
  }

  TEST(
    PerformanceWords,
    ANameIsNoTextAndALanguageWithoutTextsIsEnglish
  )
  {
    EXPECT_EQ(Words("us")("Ping"), "Ping");
    EXPECT_EQ(Words("xx")("Reason"), "Reason");
    EXPECT_EQ(Words("ru")("Super"), "Super") << "a word of the system's that the table does not have";
    EXPECT_EQ(Words().Filled("Now for {1}, {2} s", {"{2}", "3.0"}), "Now for {2}, 3.0 s");

    Reading reading;
    reading.inGame = true;
    reading.scene.players = {{.name = "Data", .speed = 2.0}};
    const std::vector<Row> rows = BuildRows(reading, Page::Simulation, Words("de"));
    EXPECT_TRUE(std::ranges::contains(rows, std::string("Data"), &Row::label)) << "a player of that name";
  }
} // namespace
