// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// How a text is shortened that its place has no room for (src/moho/ui/TextCut.h, src/scfa/core/utils/Utf8.h).

#include "moho/ui/TextCut.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

namespace
{
  using moho::CutToFit;

  /**
   * Letters of one to four bytes: Latin, accented, Cyrillic, Chinese and a picture.
   */
  const std::vector<std::string> kLetters = {"a", "\xC3\xA9", "\xD0\x91", "\xE5\xB8\xA7", "\xF0\x9F\x9A\x80"};

  /**
   * The letters of a text, or nothing when it has half of one.
   */
  std::vector<std::string> LettersOf(
    const std::string_view text
  )
  {
    std::vector<std::string> letters;
    for (std::size_t at = 0; at < text.size();) {
      bool found = false;
      for (const std::string& letter : kLetters) {
        if (text.substr(at).starts_with(letter)) {
          letters.push_back(letter);
          at += letter.size();
          found = true;
          break;
        }
      }
      if (!found) {
        return {};
      }
    }
    return letters;
  }

  std::string Joined(
    const std::vector<std::string>& letters,
    const std::size_t count
  )
  {
    std::string text;
    for (std::size_t at = 0; at < count; ++at) {
      text += letters[at];
    }
    return text;
  }

  /**
   * Each text of up to four of these letters, in each room: every letter is one wide, and so is a dot.
   */
  TEST(
    TextCut,
    ATextIsCutBetweenLetters
  )
  {
    std::vector<std::vector<std::string>> texts{{}};
    for (std::size_t at = 0; at < texts.size(); ++at) {
      if (texts[at].size() < 4) {
        for (const std::string& letter : kLetters) {
          texts.push_back(texts[at]);
          texts.back().push_back(letter);
        }
      }
    }
    ASSERT_EQ(texts.size(), 781u); // 1 + 5 + 25 + 125 + 625

    for (const std::vector<std::string>& letters : texts) {
      const std::string whole = Joined(letters, letters.size());
      for (std::size_t room = 0; room <= 8; ++room) {
        const auto widthOf = [&](const std::string& tried) {
          // Each text that is measured is whole, and the start of the one that was given.
          const bool cut = tried.ends_with("...");
          const std::string_view start = std::string_view(tried).substr(0, tried.size() - (cut ? 3 : 0));
          const std::vector<std::string> kept = LettersOf(start);
          EXPECT_TRUE(whole.starts_with(start) && (start.empty() || !kept.empty())) << testing::PrintToString(tried);
          return static_cast<float>(kept.size() + (cut ? 3 : 0));
        };
        const std::string shown = CutToFit(whole, static_cast<float>(room), widthOf);
        // With no room for the dots either they stand alone: an empty place would say that there is no value.
        const std::string expected =
          letters.size() <= room ? whole : Joined(letters, room < 3 ? 0 : std::min(room - 3, letters.size())) + "...";
        ASSERT_EQ(shown, expected) << testing::PrintToString(whole) << " in " << room;
      }
    }
  }

  TEST(
    TextCut,
    AFixedNumberOfBytesOrLettersEndsBetweenLettersToo
  )
  {
    const std::string text = "a\xC3\xA9\xF0\x9F\x9A\x80z"; // letters at 0, 1, 3 and 7, the end at 8
    const std::vector<std::size_t> whole = {0, 1, 1, 3, 3, 3, 3, 7, 8, 8};
    for (std::size_t bytes = 0; bytes < whole.size(); ++bytes) {
      EXPECT_EQ(scfa::Utf8Prefix(text, bytes), text.substr(0, whole[bytes])) << bytes;
    }
    const std::vector<std::size_t> starts = {0, 1, 3, 7, 8, 8};
    for (std::size_t letter = 0; letter < starts.size(); ++letter) {
      EXPECT_EQ(scfa::Utf8OffsetOfLetter(text, letter), starts[letter]) << letter;
    }
  }

  /**
   * Bytes that are no letter, as a name from another computer can hold, go with the letter before them.
   */
  TEST(
    TextCut,
    ATextThatIsNoUtf8IsStillCutToItsRoom
  )
  {
    const auto widthOf = [](const std::string& tried) {
      return static_cast<float>(tried.size());
    };
    EXPECT_EQ(CutToFit("ab\x80\x80\x80\x80", 5.0f, widthOf), "a...");
    EXPECT_EQ(CutToFit("\x80\x80\x80\x80\x80", 4.0f, widthOf), "...");
    EXPECT_EQ(CutToFit("abcd\xC3", 4.0f, widthOf), "a...");
  }
} // namespace
