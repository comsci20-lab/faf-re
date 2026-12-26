// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Guards the workflow that looks whether each workflow of a pull request is connected to `scfa check`, and
// that runs the tests of this folder, both for each pull request. Its look fails when these tests no longer run, and
// these fail when it is gone or switched off: whoever ends one of them hears from the other. No test here names a
// workflow, except by what it runs.
//
// Engine addition: https://github.com/Draiget/scfa-re/issues/610

#include "Rules.h"

#include <sstream>
#include <utility>

namespace
{
  using namespace rules;

  constexpr const char* kLook = "cmake -P cmake/launch/check-files.cmake";
  constexpr const char* kProof = "cmake -DPROVE=ON -P cmake/launch/check-files.cmake";
  constexpr const char* kRules =
    "ctest --test-dir build/linux-clang-x64-release-plain --output-on-failure --no-tests=error -j 4 -R \"^launch_\"";
  constexpr const char* kOnPurpose =
    "CONTRIBUTING.md, \"How to connect a check\", says how to change this rule on purpose";

  /**
   * The text of a workflow without its comments, so that a step which is commented out counts as gone. It knows no
   * strings: a `#` after a blank inside quotes ends the line here too. In the lines that these tests look for, that can
   * only make a rule fail that should hold, and never the other way round.
   */
  std::string WithoutComments(
    const std::string& yaml
  )
  {
    return std::regex_replace(yaml, std::regex(R"((\n *| +)#[^\n]*)"), "");
  }

  /** The workflow that runs `command` as a step, "" without one. */
  std::string WorkflowThatRuns(
    const Texts& texts,
    const std::string& command
  )
  {
    for (const auto& [file, text] : texts) {
      if (file.starts_with(".github/workflows/") && WithoutComments(text).contains("- run: " + command + "\n")) {
        return file;
      }
    }
    return "";
  }

  /**
   * The three steps run for each pull request, and nothing switches them off. A list of paths would have to name every
   * file that a rule reads: a pull request that changed only a workflow, a guide or the mode of a script started none
   * of these rules (https://github.com/Draiget/scfa-re/issues/825).
   */
  Breaches WaysPastTheCheck(
    const Texts& texts
  )
  {
    const std::string why =
      "what breaks a rule, such as a version in a workflow or one that `scfa check` does not know, would go "
      "unseen until somebody else's pull request fails";
    Breaches breaches;
    for (const char* const command : {kLook, kProof, kRules}) {
      const std::string file = WorkflowThatRuns(texts, command);
      if (file.empty()) {
        breaches.push_back(
          {".github/workflows", 1, std::string("no workflow runs `") + command + "`", why, kOnPurpose}
        );
        continue;
      }
      const std::string text = WithoutComments(texts.at(file));
      if (!std::regex_search(text, std::regex(R"(\n  pull_request: *\n+(  )?[a-z])"))) {
        breaches.push_back({file, 1, "not each pull request starts it", why, kOnPurpose});
      }
      static const std::regex off(
        R"(\n *(?:- )?(if: [^\n]*|continue-on-error: [^\n]*|paths-ignore:|branches[a-z-]*:))"
      );
      for (std::sregex_iterator it(text.begin(), text.end(), off), end; it != end; ++it) {
        if ((*it)[1].str() != "if: github.repository == 'Draiget/scfa-re'") {
          breaches.push_back({file, 1, "`" + (*it)[1].str() + "` can switch it off", why, kOnPurpose});
        }
      }
    }
    return breaches;
  }

  TEST(
    CheckRules,
    NothingGoesPastTheCheckOfTheWorkflows
  )
  {
    ExpectKept(WaysPastTheCheck);
  }

  TEST(
    CheckRules,
    NothingGoesPastTheCheckOfTheWorkflows_FindsEachWay
  )
  {
    const std::string file = WorkflowThatRuns(Checkout(), kLook);
    ASSERT_FALSE(file.empty());
    Texts gone = Checkout();
    gone.erase(file);
    ExpectFound(WaysPastTheCheck, gone, ".github/workflows", kLook);
    ExpectFound(WaysPastTheCheck, gone, ".github/workflows", kProof);
    ExpectFound(WaysPastTheCheck, gone, ".github/workflows", kRules);
    for (const char* const command : {kLook, kProof, kRules}) {
      const Texts without = Planted(Checkout(), file, std::string("- run: ") + command + "\n", "- run: true\n");
      ExpectFound(WaysPastTheCheck, without, ".github/workflows", command);
      const Texts ignored = Planted(Checkout(), file, std::string(command) + "\n", std::string(command) + " || true\n");
      ExpectFound(WaysPastTheCheck, ignored, ".github/workflows", command);
    }
    for (const char* const filter : {"paths: [\"src/**\"]", "paths:\n      - \"**\"", "branches: [master]"}) {
      const std::string all = "  pull_request:\n";
      ExpectFound(WaysPastTheCheck, Planted(Checkout(), file, all, all + "    " + filter + "\n"), file, "not each");
    }
    ExpectFound(WaysPastTheCheck, Planted(Checkout(), file, "  pull_request:", "  schedule:"), file, "not each");
    for (const char* const word : {"if: false", "continue-on-error: true", "paths-ignore:"}) {
      ExpectFound(WaysPastTheCheck, Planted(Checkout(), file, "", std::string("\n    ") + word + "\n"), file, word);
    }
  }

  /**
   * The linters of the workflows know the shell and not the words of a program, so a line that ctest refuses would show
   * only when its job runs, and a memory job on master runs a day later. ctest reads each line here and lists only.
   */
  Breaches TestCommandsThatDoNotStart(
    const Texts& checkout
  )
  {
    constexpr const char* kUnseen = "a job that starts no test finds no fault";
    static const std::regex start(R"(^ *(?:- )?(?:run: *)?(?:\S*/)?ctest +(-.*)$)");
    static const std::regex folder(R"(--test-dir +\S+)");
    Breaches breaches;
    static const std::regex registered(R"re(\badd_test\(\s*NAME +"?([\w.-]+))re");
    static const std::regex selected(R"re(-R +["']?\^([\w.-]+)\$?(["']|\s|$))re");
    std::set<std::string> tests;
    for (const auto& [file, text] : checkout) {
      if (file.ends_with("CMakeLists.txt") || file.ends_with(".cmake")) {
        for (std::sregex_iterator it(text.begin(), text.end(), registered), end; it != end; ++it) {
          tests.insert((*it)[1]);
        }
      }
    }
    int seen = 0;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/") || !file.ends_with(".yml")) {
        continue;
      }
      std::istringstream lines(text);
      int number = 0;
      for (std::string line; std::getline(lines, line);) {
        ++number;
        std::smatch found;
        if (!std::regex_search(line, found, start)) {
          continue;
        }
        ++seen;
        std::string words = found[1];
        if (std::smatch one; std::regex_search(words, one, selected) && !tests.contains(one[1])) {
          breaches.push_back(
            {file,
             number,
             "no CMakeLists.txt registers the test " + one[1].str(),
             kUnseen,
             "Register it with add_test."}
          );
        }
        const std::string all = "--no-tests=error";
        if (const auto at = words.find(all); at == std::string::npos) {
          breaches.push_back(
            {file, number, "ctest without --no-tests=error", kUnseen, "Add it: no test is no success."}
          );
        } else {
          words.erase(at, all.size()); // the build of this test need not have those of another system
        }
        words = std::regex_replace(words, folder, "");
        const std::string said = Output("ctest --test-dir \"" SCFA_TEST_BUILD "\" -N " + words);
        if (
          said.contains("ended with a failure") || said.contains("Error") || said.contains("RegularExpression") ||
          !said.contains("Total Tests")
        ) {
          breaches.push_back(
            {file, number, "ctest refuses its words: " + said.substr(0, 300), kUnseen, "Start it as it stands."}
          );
        }
      }
    }
    if (seen < 5) {
      breaches.push_back({".github", 0, "this rule no longer sees the lines of ctest", kUnseen, "Mend this rule."});
    }
    return breaches;
  }

  /** Why the parts of the test <name> in <ctest>, what `ctest --show-only=json-v1` says of them, leave a case out, or
   * "". GoogleTest gives each case to one of GTEST_TOTAL_SHARDS parts, so each part has to be there with the same
   * total. */
  std::string PartsLeftOut(
    const std::string& ctest,
    const std::string& name = "launch"
  )
  {
    const auto all = [&](const std::string& pattern) {
      std::multiset<int> numbers;
      const std::regex wanted(pattern);
      for (std::sregex_iterator it(ctest.begin(), ctest.end(), wanted), end; it != end; ++it) {
        numbers.insert(std::stoi((*it)[1]));
      }
      return numbers;
    };
    const std::multiset<int> parts = all("\"name\" : \"" + name + "_(\\d+)\"");
    const std::multiset<int> totals = all(R"re("GTEST_TOTAL_SHARDS=(\d+)")re");
    const std::multiset<int> indexes = all(R"re("GTEST_SHARD_INDEX=(\d+)")re");
    if (parts.empty()) {
      return "ctest has no part of " + name;
    }
    const int count = static_cast<int>(parts.size());
    if (std::cmp_not_equal(totals.count(count), count) || totals.size() != parts.size()) {
      return "not every part divides the cases by " + std::to_string(count);
    }
    std::multiset<int> wanted;
    for (int index = 0; index < count; ++index) {
      wanted.insert(index);
    }
    return indexes == wanted ? "" : "a part is there twice or not at all";
  }

  TEST(
    CheckRules,
    ThePartsOfLaunchHaveEachCase
  )
  {
    const std::string said =
      Output("ctest --test-dir \"" SCFA_TEST_BUILD "\" --show-only=json-v1 -R \"^launch_[0-9]+$\"");
    EXPECT_EQ(PartsLeftOut(said), "") << said;
    // The others in parts (cmake/ScfaTestParts.cmake). Not every build has their programs.
    for (const std::string name : {"math_dump", "online"}) {
      const std::string of =
        Output("ctest --test-dir \"" SCFA_TEST_BUILD "\" --show-only=json-v1 -R \"^" + name + "_[0-9]+$\"");
      if (of.contains("\"" + name + "_")) {
        EXPECT_EQ(PartsLeftOut(of, name), "") << of;
      }
    }
  }

  TEST(
    CheckRules,
    ThePartsOfLaunchHaveEachCase_FindsEachWithout
  )
  {
    const auto part = [](const int name, const int total, const int index) {
      return "\"name\" : \"launch_" + std::to_string(name) + "\", \"GTEST_TOTAL_SHARDS=" + std::to_string(total) +
        "\", \"GTEST_SHARD_INDEX=" + std::to_string(index) + "\"\n";
    };
    EXPECT_EQ(PartsLeftOut(part(1, 2, 0) + part(2, 2, 1)), "");
    EXPECT_NE(PartsLeftOut(""), "");
    EXPECT_NE(PartsLeftOut(part(1, 2, 0)), "") << "a part that is gone";
    EXPECT_NE(PartsLeftOut(part(1, 2, 0) + part(2, 2, 0)), "") << "one part twice";
    EXPECT_NE(PartsLeftOut(part(1, 2, 0) + part(2, 3, 1)), "") << "another total";
    EXPECT_NE(PartsLeftOut(part(1, 2, 0) + "\"name\" : \"launch_2\"\n"), "") << "a part without its number";
    EXPECT_NE(PartsLeftOut(part(1, 2, 0) + part(2, 2, 1), "online"), "") << "the parts of another test";
  }

  TEST(
    CheckRules,
    EachTestCommandOfAWorkflowStarts
  )
  {
    ExpectKept(TestCommandsThatDoNotStart);
  }

  TEST(
    CheckRules,
    EachTestCommandOfAWorkflowStarts_FindsEach
  )
  {
    const auto expect = [](const char* file, const std::string& from, const std::string& to, const std::string& part) {
      SCOPED_TRACE(to);
      ExpectFound(TestCommandsThatDoNotStart, Planted(Checkout(), file, from, to), file, part);
    };
    constexpr const char* kMemory = ".github/workflows/asan.yml";
    expect(kMemory, "--no-tests=error -j 4 ", "--no-tests=error -j 4", "ctest refuses its words"); // a lost space
    expect(kMemory, "--output-on-failure", "--output-of-failure", "ctest refuses its words");
    expect(kMemory, " --no-tests=error", "", "ctest without --no-tests=error");
    expect(".github/workflows/check-files.yml", "\"^launch_\"", "\"^(launch_\"", "ctest refuses its words");
    const Texts gone = Planted(Checkout(), "tests/launch/CMakeLists.txt", "add_test(NAME compiler_cache ", "message(");
    ExpectFound(
      TestCommandsThatDoNotStart, gone, ".github/workflows/windows-commands.yml", "registers the test compiler_cache"
    );
  }

  TEST(
    CheckRules,
    TheCheckOfTheWorkflowsFindsEachMistake
  )
  {
    // It plants them itself, in the files that are there, and reads and prints only.
    const std::string said =
      Prints("-DPROVE=ON -P \"" + (kSource / "cmake/launch/check-files.cmake").generic_string() + "\"");
    EXPECT_TRUE(std::regex_search(said, std::regex(R"((^|\n)[1-9][0-9]+ mistakes were planted, and each was found\.)")))
      << said;
  }

  // It deletes folders in a place that may hold other things, and its logs are all that tells why it failed.
  TEST(
    CheckRules,
    TheCheckOfThePresetsDeletesItsOwnFolderAlone
  )
  {
    const auto said = [](const std::string& of) {
      return Prints(
        "-DCASE=" + of + " \"-DSCRATCH=" SCFA_TEST_BUILD "/tests/launch/check-presets\" -P \"" +
        (kSource / "tests/launch/check-presets.cmake").generic_string() + "\""
      );
    };
    const std::string right = said("right");
    EXPECT_TRUE(right.contains("Right: ") && right.contains("a warning, with [a] bracket")) << right;
    EXPECT_TRUE(right.ends_with("left: 2 folders, 0 logs, 0 builds\n")) << right;
    const std::string wrong = said("wrong");
    EXPECT_TRUE(wrong.contains("Not as it should be: ") && wrong.contains("The logs are in")) << wrong;
    EXPECT_TRUE(wrong.ends_with("left: 3 folders, 2 logs, 0 builds\n")) << wrong;
    const std::string worker = said("worker");
    EXPECT_TRUE(worker.contains("ended badly") && worker.contains("The logs are in")) << worker;
    EXPECT_TRUE(worker.ends_with("left: 3 folders, 1 logs, 0 builds\n")) << worker;
    const std::string path = said("path");
    EXPECT_TRUE(path.contains("is no name for a preset")) << path;
    EXPECT_TRUE(path.ends_with("left: 2 folders, 0 logs, 0 builds\n")) << path;
    for (const std::string& one : {right, wrong, worker, path}) {
      EXPECT_FALSE(one.contains("IS GONE")) << one;
    }
  }
} // namespace
