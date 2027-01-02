// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * The compiler's own calling conventions are written through platform/CallingConventions.h alone, which leaves them out
 * where the compiler makes wrong code of them. Every script of the game crashed on Windows for ARM64 before it did
 * (issue #1159), and a function with the other one changed a value of its caller without a word.
 */

#include "Rules.h"

#include <set>
#include <utility>

using namespace rules;

namespace
{
  Breaches ConventionsInOnePlace(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (file == "src/platform/CallingConventions.h" || !text.contains("preserve_")) {
        continue;
      }
      std::string before; // the two names in front
      std::string last;
      cpp_text::Reader reader(text);
      while (const auto piece = reader.Next()) { // also in a macro: the interpreter's functions begin with one
        if (piece->kind != cpp_text::Kind::Name) {
          continue;
        }
        const std::string word = std::exchange(last, std::string(piece->whole));
        const std::string asked = std::exchange(before, word);
        static const std::set<std::string> kOwn = {
          "preserve_none", "preserve_most", "preserve_all", "__preserve_none__", "__preserve_most__", "__preserve_all__"
        };
        if (!kOwn.contains(last) || asked == "__has_cpp_attribute") {
          continue;
        }
        breaches.push_back(
          {file,
           piece->line,
           last + " by its own name",
           "on Windows for ARM64 the compiler writes over the return address or a register of the caller in such a "
           "function",
           "Write SCFA_PRESERVE_NONE or SCFA_PRESERVE_MOST (src/platform/CallingConventions.h)"}
        );
      }
    }
    return breaches;
  }

  const Texts& Engine()
  {
    static const Texts texts = [] {
      Texts all;
      Read(all, "src", std::regex(R"(.*\.(cpp|h|inl|c))"));
      return all;
    }();
    return texts;
  }

  TEST(
    ConventionRules,
    TheCompilersConventionsAreWrittenInOnePlace
  )
  {
    const Breaches breaches = ConventionsInOnePlace(Engine());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    ConventionRules,
    TheCompilersConventionsAreWrittenInOnePlace_FindsEachMistake
  )
  {
    const std::string file = "src/moho/unit/UnitTickStamps.h";
    for (const char* const mistake :
         {"[[gnu::noinline, clang::preserve_most]] void F();\n",
          "[[clang::preserve_none]] void F();\n",
          "#define MAKE(name) \\\n  [[clang::preserve_none, gnu::noinline]] static void name()\n",
          "__attribute__((preserve_all)) void F();\n"}) {
      ExpectFound(ConventionsInOnePlace, Planted(Engine(), file, "", mistake), file, "preserve_");
    }
    const std::string fine = "src/a/Fine.cpp";
    EXPECT_TRUE(ConventionsInOnePlace({{fine, "// preserve_none\nSCFA_PRESERVE_NONE void F();\n"}}).empty());
    EXPECT_TRUE(ConventionsInOnePlace({{fine, "#if __has_cpp_attribute(clang::preserve_none)\n#endif\n"}}).empty());
  }
} // namespace
