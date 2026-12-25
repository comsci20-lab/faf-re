// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// A version of a tool stands in cmake/settings/tools.cmake, and an option of a build in the other files of
// cmake/settings. These rules find each second place. docs/development/TOOLCHAINS.md says why there is none and how a
// version is raised.
#include "Rules.h"

namespace
{
  using namespace rules;

  constexpr const char* kTools = "cmake/settings/tools.cmake";
  constexpr const char* kOneFile = ". See docs/rules/every-tool-version-stands-in-one-file.md";
  constexpr const char* kTheirSource = ". See docs/rules/workflows-take-versions-and-settings-from-their-source.md";
  constexpr const char* kCheck = ".github/workflows/net-compat.yml"; // one of the workflows, to plant defects in
  constexpr const char* kReplays = ".github/workflows/replay-check.yml";

  /** The rows of tools.cmake, such as "LINUX llvm", with what stands behind each word of the row. */
  using Tools = std::map<std::string, std::map<std::string, std::vector<std::string>>>;

  Tools ToolsOf(
    const Texts& texts
  )
  {
    static const std::regex keys("RELEASE|FLOOR|NOFLOOR|NEWEST|HELD|PACKAGE|SHA256|SIGNED|UNCHECKED");
    Tools tools;
    for (const Command& row : CommandsOf(texts, R"(cmake/settings/tools\.cmake)")) {
      if (row.name != "scfa_tool") {
        continue;
      }
      auto& tool = tools[row.At(0) + " " + row.At(1)];
      std::string key;
      for (std::size_t i = 2; i < row.words.size(); ++i) {
        const std::string& word = row.words[i].text;
        if (std::regex_match(word, keys)) {
          key = word;
          tool[key];
        } else {
          tool[key].push_back(word);
        }
      }
    }
    return tools;
  }

  std::string ValueOf(
    const Tools& tools,
    const std::string& name,
    const std::string& key = "RELEASE"
  )
  {
    const auto tool = tools.find(name);
    if (tool == tools.end() || !tool->second.contains(key) || tool->second.at(key).empty()) {
      return "";
    }
    return tool->second.at(key).front();
  }

  /** What tools.cmake lets a workflow write itself, with the reason. */
  bool IsAllowed(
    const Texts& texts,
    const std::string& file,
    const std::string& line
  )
  {
    return std::ranges::any_of(CommandsOf(texts, R"(cmake/settings/tools\.cmake)"), [&](const Command& row) {
      return row.name == "scfa_workflow_writes" && (row.At(0) == "ANY" || file.ends_with("/" + row.At(0) + ".yml")) &&
        row.At(2).size() > 15 && line.contains(row.At(1));
    });
  }

  /** The lines of the workflows and of the actions that they share, without comments. */
  void ForEachLineOfWorkflows(
    const Texts& texts,
    const std::function<void(const std::string& file, int number, const std::string& line)>& look
  )
  {
    for (const auto& [file, text] : texts) {
      if (!file.starts_with(".github/workflows/") && !file.starts_with(".github/actions/")) {
        continue;
      }
      for (const auto& [number, line] : Lines(text)) {
        const std::string code = line.substr(0, line.starts_with("#") ? 0 : line.find(" #"));
        look(file, number, code.substr(0, code.find_last_not_of(' ') + 1));
      }
    }
  }

  /** Something that a workflow would write by hand. */
  struct Kind
  {
    std::string name;
    std::regex pattern;
    std::string source;
    std::string planted; ///< a line that this kind finds
    bool inActions;      ///< whether the shared actions may not have it either
  };

  const std::vector<Kind>& VersionKinds()
  {
    static const std::vector<Kind> kinds{
      {"a version in the environment",
       std::regex(R"(\b(\w+_)?VERSION: *["']?\d)"),
       "cmake/settings/tools.cmake, through .github/actions/tools",
       "      SWIFT_VERSION: \"6.2\"",
       true},
      {"a version of a language",
       std::regex(R"(\b[a-z]+-version: *["']?\d)"),
       "cmake/settings/tools.cmake, through .github/actions/python",
       "          java-version: 21",
       true},
      {"Python set up by hand",
       std::regex(R"(uses: actions/setup-python@)"),
       ".github/actions/python",
       "      - uses: actions/setup-python@6d4fd22b20465ccc0f7354476588e8df7c9ca0e0",
       false},
      {"packages of Python",
       std::regex(R"(\bpip3? install\b)"),
       ".github/actions/python, with rows in cmake/settings/tools.cmake",
       "      - run: python -m pip install pillow",
       false},
      {"packages of the system",
       std::regex(R"(\b(apt-get|apt|brew|choco|winget) install\b)"),
       "tools/linux/toolchain.sh or an action in .github/actions",
       "      - run: sudo apt-get install -y ninja-build",
       true},
      {"an installation of LLVM or the NDK",
       std::regex(R"(llvmorg-|\bsdkmanager\b)"),
       ".github/actions/windows-build or .github/actions/android-build",
       "          yes | sdkmanager --install \"ndk;$NDK\"",
       false},
      {"a list of dependencies",
       std::regex(R"(SCFA_DEPENDENCIES_ONLY)"),
       "the configure, which fetches what its preset needs",
       "      - run: cmake -DSCFA_DEPENDENCIES_ONLY=\"zstd\" -P cmake/ScfaDependencies.cmake",
       true},
      {"an action without the commit of its release",
       std::regex(R"(uses: (?!\$/|[\w./-]+@[0-9a-f]{40}$).)"),
       "the release: its commit with the version behind it, or $/.github/actions/<name> for one of ours",
       "      - uses: actions/cache@v6",
       true},
    };
    return kinds;
  }

  const std::vector<Kind>& OptionKinds()
  {
    static const std::vector<Kind> kinds{
      {"an option of the compiler or the linker",
       std::regex(
         R"re((^|[ "'=])(-O([0-3sz]|fast)\b|-(march|mcpu|mtune)=|-flto|-ffast-math|-ffp-|-fprofile-|/arch:|/O[12dx]\b|/GL\b|/LTCG))re"
       ),
       "cmake/settings, by the SCFA_MODE of a preset",
       "      - run: clang++ -O3 -c x.cpp",
       true},
      {"flags for the compiler or the linker",
       std::regex(R"(\b(C|CXX|LD|CPP)FLAGS\b|CMAKE_\w+_FLAGS|CMAKE_BUILD_TYPE|CMAKE_INTERPROCEDURAL)"),
       "cmake/settings, by the SCFA_MODE of a preset",
       "      - run: cmake --preset clang-x64-release -DCMAKE_CXX_FLAGS=-g",
       true},
      {"a mode, a processor or a profile of a build",
       std::regex(R"(-DSCFA_(MODE|PROCESSOR|PGO_PROFILE)\b)"),
       "a preset, or `scfa package` with --processor",
       "      - run: cmake --preset clang-x64-release -DSCFA_MODE=PLAIN",
       true},
    };
    return kinds;
  }

  Breaches HandWritten(
    const Texts& texts,
    const std::vector<Kind>& kinds
  )
  {
    Breaches breaches;
    ForEachLineOfWorkflows(texts, [&](const std::string& file, const int number, const std::string& line) {
      for (const Kind& kind : kinds) {
        const bool here = kind.inActions || file.starts_with(".github/workflows/");
        if (here && std::regex_search(line, kind.pattern) && !IsAllowed(texts, file, line)) {
          breaches.push_back(
            {file,
             number,
             kind.name + ": " + line.substr(line.find_first_not_of(' ')),
             "the next change of it reaches one place and not this one",
             "Take it from " + kind.source + kTheirSource +
               ". What a workflow has to write itself has a row scfa_workflow_writes with "
               "the reason in " +
               kTools}
          );
        }
      }
    });
    return breaches;
  }

  /** The releases and digests of tools.cmake that also stand in another file. */
  Breaches SecondPlaces(
    const Texts& texts
  )
  {
    std::map<std::string, std::string> values;
    for (const auto& [name, tool] : ToolsOf(texts)) {
      for (const auto& [key, words] : tool) {
        for (const std::string& word : words) { // a shorter version can be a number of anything
          if (
            (key == "RELEASE" || key == "SHA256") && std::regex_match(word, std::regex(R"(\d+\.\d+\.\d+|[0-9a-f]{64})"))
          ) {
            values[word] = name;
          }
        }
      }
    }
    Breaches breaches;
    static const std::regex places(R"((\.github|cmake|launch|tools/linux|android)/.*|scfa(\.cmd)?|README\.md)");
    for (const auto& [file, text] : texts) {
      // The lock file of Python's packages has its own digests, and Dependabot raises it.
      if (file == kTools || !std::regex_match(file, places) || file.ends_with("requirements.txt")) {
        continue;
      }
      for (const auto& [value, name] : values) {
        for (std::size_t at = text.find(value); at != std::string::npos; at = text.find(value, at + 1)) {
          const auto isDigit = [&](const std::size_t place) {
            return place < text.size() && std::isdigit(static_cast<unsigned char>(text[place])) != 0;
          };
          const bool partOfAnother = isDigit(at + value.size()) ||
            (at > 0 && (isDigit(at - 1) || (text[at - 1] == '.' && at > 1 && isDigit(at - 2))));
          // The address of a source at the release that somebody read is a fact about that release.
          const std::size_t line = text.rfind('\n', at) + 1;
          if (!partOfAnother && !text.substr(line, at - line).contains("/blob/")) {
            breaches.push_back(
              {file,
               LineAt(text, at),
               value + ", the version of " + name,
               "one of two places is forgotten when the version is raised, and then a check and the release, or two "
               "players' games, are built with different tools",
               std::string("Read it from ") + kTools + ", or name its row there" + kOneFile}
            );
          }
        }
      }
    }
    // A compiler's version in any other form too: one that differs from the file is the one that does harm.
    static const std::regex compilers(
      R"re((^|[^a-z])(((llvm(org)?|clang(-cl|\+\+)?|lld(-link)?|libc\+\+|ndk)([_ -]?version)?[^a-z0-9]{1,6}\d+\.\d)|)re"
      R"re(((clang|llvm|lld|libc\+\+|libunwind)[a-z0-9+]*(-[a-z]+)*-\d\d($|[^0-9.]))))re",
      std::regex::icase
    );
    // A guide may name neither a compiler's major version: it is raised without one of the forms above.
    static const std::regex majors(R"re((clang(-cl)?|LLVM|lld|libc\+\+) \d\d(?!\.?\d))re", std::regex::icase);
    static const std::regex scripts(
      R"((\.github|cmake|launch|tools|scripts|android)/.*|scfa(\.cmd)?|README\.md|CONTRIBUTING\.md)"
    );
    const std::string glibc = ValueOf(ToolsOf(texts), "LINUX oldest-glibc");
    const std::regex oldest(
      "(^|[^0-9.])" + std::regex_replace(glibc, std::regex(R"(\.)"), "\\.") + "($|[^0-9.]|\\.($|[^0-9]))"
    );
    for (const auto& [file, text] : texts) {
      if (file == kTools || !std::regex_match(file, scripts) || file.ends_with("requirements.txt")) {
        continue;
      }
      for (const auto& [number, line] : Lines(text)) {
        if (
          !line.contains("/blob/") && !line.contains("clang-format") &&
          (std::regex_search(line, compilers) || (file.ends_with(".md") && std::regex_search(line, majors)))
        ) {
          breaches.push_back(
            {file,
             number,
             "a compiler's version: " + line.substr(0, 100),
             "it stays behind when the row in " + std::string(kTools) + " is raised",
             std::string("Read it from there, or name the row") + kOneFile}
          );
        }
        // What a comment says of a version of glibc is a fact about that one.
        const std::string code =
          file.ends_with(".md") ? line : line.substr(0, line.starts_with("#") ? 0 : line.find(" #"));
        if (!glibc.empty() && std::regex_search(code, oldest)) {
          breaches.push_back(
            {file,
             number,
             "the oldest glibc: " + line.substr(0, 100),
             "a check asks for another one than the game that players get",
             std::string("Leave it to tools/release/linux/elf_glibc_versions.py, or name the row") + kOneFile}
          );
        }
      }
    }
    return breaches;
  }

  Breaches VersionsElsewhere(
    const Texts& texts
  )
  {
    Breaches breaches = SecondPlaces(texts);
    const Breaches written = HandWritten(texts, VersionKinds());
    breaches.insert(breaches.end(), written.begin(), written.end());

    std::map<std::string, std::string> commits; // of each action, wherever it is used
    ForEachLineOfWorkflows(texts, [&](const std::string& file, const int number, const std::string& line) {
      static const std::regex use(R"(uses: ([\w-]+/[\w-]+)[\w/-]*@([0-9a-f]{40}))");
      std::smatch found;
      if (std::regex_search(line, found, use) && commits.emplace(found[1], found[2]).first->second != found[2]) {
        breaches.push_back(
          {file,
           number,
           "another version of " + found[1].str(),
           "the same step does two things in two workflows",
           std::string("Write the commit and the version that the others have. Dependabot raises all together") +
             kOneFile}
        );
      }
    });
    return breaches;
  }

  Breaches OptionsInWorkflows(
    const Texts& texts
  )
  {
    Breaches breaches = HandWritten(texts, OptionKinds());
    std::set<std::string> switches;
    for (const Command& row : CommandsOf(texts, R"(cmake/settings/modes\.cmake)")) {
      if (row.name == "scfa_switch" && !row.At(1).empty()) {
        switches.insert("-D" + row.At(1) + "=");
      }
    }
    ForEachLineOfWorkflows(texts, [&](const std::string& file, const int number, const std::string& line) {
      for (const std::string& name : switches) {
        if (line.contains(name) && !IsAllowed(texts, file, line)) {
          breaches.push_back(
            {file,
             number,
             name + " by hand",
             "what the workflow builds is not what the preset of that name says",
             std::string("Use a preset whose SCFA_MODE has it (cmake/settings/modes.cmake)") + kTheirSource}
          );
        }
      }
    });
    return breaches;
  }

  /** What GitHub and CMake read before any file, so that others have a copy of it. */
  Breaches CopiesThatDiffer(
    const Texts& texts
  )
  {
    const Tools tools = ToolsOf(texts);
    std::set<std::string> runners;
    for (const auto& [name, tool] : tools) {
      if (name.contains(" runner")) {
        runners.insert(ValueOf(tools, name));
      }
    }
    struct Copy
    {
      std::regex pattern;
      std::set<std::string> right;
      std::string rows;
    };
    const std::vector<Copy> copies{
      {std::regex(R"(\b((ubuntu|windows|macos|xcode)-(latest|\d)[\w.-]*))"), runners, "the rows `runner`"},
      {std::regex(R"re((?:image|container|FROM):? +["']?((?:ubuntu|debian|redis|alpine):[^ "']+))re"),
       {ValueOf(tools, "LINUX image"), ValueOf(tools, "ALL redis")},
       "LINUX image or ALL redis"},
      {std::regex(R"re(["'](3[0-9]{3})["'])re"),
       {ValueOf(tools, "ALL faf-game"), ValueOf(tools, "ALL faf-game-of-call-hashes")},
       "ALL faf-game or ALL faf-game-of-call-hashes"},
    };
    Breaches breaches;
    const auto compare = [&](const std::string& file, const int number, const std::string& line) {
      for (const Copy& copy : copies) {
        for (std::sregex_iterator found(line.begin(), line.end(), copy.pattern), end; found != end; ++found) {
          if (!copy.right.contains((*found)[1])) {
            breaches.push_back(
              {file,
               number,
               (*found)[1].str() + " is not what " + kTools + " names",
               "the workflow checks another system or another game than the one of the release",
               "Write the value of " + copy.rows + ", or change it there and in every copy" + kTheirSource}
            );
          }
        }
      }
    };
    ForEachLineOfWorkflows(texts, compare);
    const std::string docker = "tools/linux/Dockerfile";
    for (const auto& [number, line] : Lines(texts.at(docker))) {
      compare(docker, number, line);
    }

    const std::string floor = ValueOf(tools, "ALL cmake", "FLOOR");
    for (const Command& row : CommandsOf(texts, R"((CMakeLists\.txt|cmake/.*\.cmake))")) {
      const bool names = row.name == "cmake_minimum_required" || (row.name == "cmake_policy" && row.At(0) == "VERSION");
      if (names && row.At(1) != floor) {
        breaches.push_back(
          {row.file,
           row.line,
           row.name + " with " + row.At(1),
           "the parts of one build accept different releases of CMake, or follow different policies",
           "Write " + floor + ", the FLOOR of ALL cmake in " + kTools}
        );
      }
    }
    return breaches;
  }

  /**
   * Containers that a workflow names itself, though it builds a commit that somebody chooses.
   */
  Breaches ContainersOfAnotherCommit(
    const Texts& texts
  )
  {
    static const std::regex container(R"(\bcontainer: +["']?[a-z]+:)");
    Breaches breaches;
    ForEachLineOfWorkflows(texts, [&](const std::string& file, const int number, const std::string& line) {
      if (
        texts.at(file).contains("inputs.ref") && std::regex_search(line, container) && !IsAllowed(texts, file, line)
      ) {
        breaches.push_back(
          {file,
           number,
           "`inputs.ref` is built in the container of the workflow's own commit",
           "a commit that raises the compiler or the image is tested with the old one",
           std::string("Take it from .github/actions/tools with `commit:`, in a job before this one") + kTheirSource}
        );
      }
    });
    return breaches;
  }

  /** A comparison that names a version and is no limit, with the reason. */
  struct NoLimit
  {
    std::string file;
    std::string part;
    std::string reason;
  };

  const std::vector<NoLimit>& NoLimits()
  {
    static const std::vector<NoLimit> all{
      {"cmake/ScfaBuildInfo.cmake", "SCFA_EXPECT_VERSION", "the version of the game that is being released"},
      {"cmake/ScfaToolUpdates.cmake", "VERSION_GREATER", "finds the newest of a list"},
      {"cmake/ScfaTools.cmake", "number VERSION_GREATER release", "a line for `scfa health`; it stops nothing"},
      {"cmake/ScfaTools.cmake",
       "early AND NOT number VERSION_GREATER floor",
       "a release candidate comes before its release"},
      {"cmake/ScfaXcode.cmake", "of_RELEASED AND has STREQUAL version", "for a workflow, whose program is released"},
      {"cmake/launch/commands/package.cmake", "option STREQUAL \"version\"", "the word of an option"},
      {"cmake/launch/commands/update.cmake", "version", "the version of a mod"},
      {"cmake/toolchains/clang-cl-common.cmake", "VERSION_GREATER SCFA_WINSDK_VERSION", "takes the newest SDK"},
      {"tools/linux/toolchain.sh", "${VERSION_ID:?}", "which system it is; the others get packages too"},
      {"src/CMakeLists.txt", "SCFA_UCRT_LIB_VERSION", "a note on the C library that is linked; it stops nothing"},
    };
    return all;
  }

  /** Whatever asks for one exact version, or has an upper end. */
  Breaches ExactVersions(
    const Texts& texts
  )
  {
    static const std::regex builds(R"((.*/)?CMakeLists\.txt|.*\.cmake)");
    static const std::regex exact(
      R"(\bVERSION_(EQUAL|LESS_EQUAL|GREATER)\b|\bEXACT\b)"
      R"(|(VERSION|[Vv]ersion|[Rr]evision|PINNED)[A-Za-z_]*[}"]* (STR)?EQUAL\b)"
      R"(|\b(STR)?EQUAL [^ ]*(VERSION|[Vv]ersion|[Rr]evision|PINNED))"
    );
    static const std::regex scripts(R"(.*\.(sh|ps1|command)|\.github/(workflows|actions)/.*\.yml)");
    static const std::regex exact_there(
      R"(\[ [^\]]*\$\{?(\w*(version|VERSION)|installed)[^\]]* !?=)"
      R"(|\$\w*([Vv]ersion|VERSION)\w* -(eq|ne|le|lt) )"
    );
    static const std::regex packages(R"((.*/)?(requirements[^/]*\.in|pyproject\.toml|package\.json))");
    static const std::regex limited(
      R"((python|node|npm|requires-python)["' ]*[:=] *["'](=|<|\d+(\.\d+)*["']|.*<)|^[\w-]+ *(==|<))"
    );
    Breaches breaches;
    std::set<std::string> used;
    for (const auto& [file, text] : texts) {
      const bool build = std::regex_match(file, builds);
      const bool script = !build && std::regex_match(file, scripts);
      if (!build && !script && !std::regex_match(file, packages)) {
        continue;
      }
      const std::regex& wrong = build ? exact : script ? exact_there : limited;
      for (const auto& [number, line] : Lines(text)) {
        const std::string code = line.substr(0, line.find('#'));
        if (!std::regex_search(code, wrong)) {
          continue;
        }
        const auto known = std::ranges::find_if(NoLimits(), [&](const NoLimit& one) {
          return file == one.file && code.contains(one.part);
        });
        if (known != NoLimits().end()) {
          used.insert(known->file + known->part);
          continue;
        }
        breaches.push_back(
          {file,
           number,
           "asks for one exact version, or has an upper end: " + code.substr(code.find_first_not_of(' ')),
           "whoever has a newer one that works is refused",
           std::string("Call scfa_at_least with a FLOOR in ") + kTools + ". See docs/rules/a-version-is-a-minimum.md"}
        );
      }
    }
    for (const NoLimit& one : NoLimits()) {
      if (!used.contains(one.file + one.part)) {
        breaches.push_back(
          {one.file,
           1,
           "no longer has `" + one.part + "`",
           "the exception waits for a limit to hide",
           "Delete its line in NoLimits"}
        );
      }
    }
    return breaches;
  }

  /** Rows that nobody can keep up to date, or whose download nobody can check. */
  Breaches RowsWithGaps(
    const Texts& texts
  )
  {
    Breaches breaches;
    const Tools tools = ToolsOf(texts);
    static const std::regex digests("[0-9a-f]{64}|(pypi-)?(windows|linux|macos)-(x64|arm64)|any");
    for (const Command& row : CommandsOf(texts, R"(cmake/settings/tools\.cmake)")) {
      if (row.name != "scfa_tool") {
        continue;
      }
      const std::string name = row.At(0) + " " + row.At(1);
      const auto& tool = tools.at(name);
      const auto wrong = [&](const std::string& what, const std::string& why, const std::string& todo) {
        breaches.push_back({kTools, row.line, name + " " + what, why, todo});
      };
      if (
        !std::regex_match(ValueOf(tools, name, "FLOOR"), std::regex(R"(\d+(\.\d+)*)")) &&
        ValueOf(tools, name, "NOFLOOR").empty()
      ) {
        wrong(
          "has no FLOOR",
          "nobody knows what a build of one's own needs",
          "Add FLOOR <the oldest version that has built it>, or NOFLOOR with the reason. "
          "See docs/rules/a-version-is-a-minimum.md"
        );
      }
      if (!tool.contains("NEWEST") && !tool.contains("HELD")) {
        wrong(
          "has neither NEWEST nor HELD",
          "tool-updates.yml cannot say that a newer one is out, and nobody can tell why it does not ask",
          "Add NEWEST <where to ask>, or HELD with the reason"
        );
      }
      const bool image = ValueOf(tools, name).contains("@sha256:");
      const bool proved = std::regex_match(ValueOf(tools, name, "SIGNED"), std::regex("[0-9A-F]{40}"));
      if (!image && !tool.contains("SHA256") && !proved && ValueOf(tools, name, "UNCHECKED").size() < 20) {
        wrong(
          "has neither a digest nor the reason why not",
          "whoever can change the file at its source runs a program of his in our builds",
          "Add SHA256, SIGNED <the 40 digits of the key's fingerprint>, or UNCHECKED with the reason"
        );
      }
      if (tool.contains("SHA256")) {
        for (const std::string& digest : tool.at("SHA256")) {
          if (!std::regex_match(digest, digests)) {
            wrong("has the digest " + digest, "nobody can check the download", "Write <system>-<processor> <SHA-256>");
          }
        }
      }
    }
    return breaches;
  }

  Breaches IncludesOfTheFile(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const Command& row : CommandsOf(texts, R"((CMakeLists\.txt|cmake/.*\.cmake))")) {
      if (row.name == "include" && row.At(0).ends_with("settings/tools.cmake")) {
        breaches.push_back(
          {row.file,
           row.line,
           std::string("includes ") + kTools,
           "Replay check and Nightly release take the file of the commit that they build. Included, it runs what the "
           "author of that commit wrote, beside the secrets of the workflow",
           "Read it with scfa_tool_of (cmake/ScfaTools.cmake)"}
        );
      }
    }
    return breaches;
  }

  /** The rule finds what is planted behind the last line of `file`. */
  void ExpectFoundAtTheEnd(
    const Rule& rule,
    const std::string& file,
    const std::string& line,
    const std::string& part
  )
  {
    ExpectFound(rule, Planted(Checkout(), file, "", "\n" + line + "\n"), file, part);
  }

  TEST(
    ToolRules,
    VersionsStandInOneFile
  )
  {
    ExpectKept(VersionsElsewhere);
  }

  TEST(
    ToolRules,
    VersionsStandInOneFile_FindsEach
  )
  {
    const std::string llvm = ValueOf(ToolsOf(Checkout()), "WINDOWS llvm");
    ExpectFoundAtTheEnd(VersionsElsewhere, "cmake/ScfaTools.cmake", "set(V " + llvm + ")", llvm);
    ExpectFoundAtTheEnd(VersionsElsewhere, "README.md", "It needs LLVM " + llvm + ".", llvm);
    ExpectFoundAtTheEnd(VersionsElsewhere, "README.md", "It needs clang 77.1.", "a compiler's version");
    ExpectFoundAtTheEnd(VersionsElsewhere, "scfa", "# /usr/lib/llvm-77/bin", "a compiler's version");
    for (const char* const text : {"Linux builds use clang 77 there.", "It has libc++ 77, which", "Use clang-cl 77."}) {
      ExpectFoundAtTheEnd(VersionsElsewhere, "CONTRIBUTING.md", text, "a compiler's version");
    }
    const std::string glibc = ValueOf(ToolsOf(Checkout()), "LINUX oldest-glibc");
    ExpectFoundAtTheEnd(VersionsElsewhere, "tools/release/linux/package.sh", "glibc_max=" + glibc, "the oldest glibc");
    ExpectFoundAtTheEnd(
      VersionsElsewhere, kCheck, "      - run: x.py --max " + glibc + " --report", "the oldest glibc"
    );
    ExpectFoundAtTheEnd(VersionsElsewhere, "README.md", "It needs glibc " + glibc + ".", "the oldest glibc");
    for (const Kind& kind : VersionKinds()) {
      ExpectFoundAtTheEnd(VersionsElsewhere, kCheck, kind.planted, kind.name);
    }
    const std::string other = "      - uses: actions/checkout@" + std::string(40, 'a');
    ExpectFoundAtTheEnd(VersionsElsewhere, kReplays, other, "another version of actions/checkout");
  }

  TEST(
    ToolRules,
    WorkflowsWriteNoOption
  )
  {
    ExpectKept(OptionsInWorkflows);
  }

  TEST(
    ToolRules,
    WorkflowsWriteNoOption_FindsEach
  )
  {
    for (const Kind& kind : OptionKinds()) {
      ExpectFoundAtTheEnd(OptionsInWorkflows, kCheck, kind.planted, kind.name);
    }
    ExpectFoundAtTheEnd(
      OptionsInWorkflows,
      kCheck,
      "      - run: cmake --preset clang-x64-release -DSCFA_THINLTO=OFF",
      "-DSCFA_THINLTO= by hand"
    );
    ExpectFound(
      OptionsInWorkflows,
      Planted(Checkout(), kTools, "scfa_workflow_writes(replay-check", "scfa_workflow_writes(asan"),
      kReplays,
      "-DSCFA_CALL_HASH_BUILD= by hand"
    );
  }

  TEST(
    ToolRules,
    CopiesInWorkflowsAreEqual
  )
  {
    ExpectKept(CopiesThatDiffer);
  }

  TEST(
    ToolRules,
    CopiesInWorkflowsAreEqual_FindsEach
  )
  {
    const Tools tools = ToolsOf(Checkout());
    const auto plant = [](const std::string& file, const std::string& from, const std::string& to) {
      ExpectFound(CopiesThatDiffer, Planted(Checkout(), file, from, to), file, to);
    };
    plant(kCheck, ValueOf(tools, "WINDOWS runner"), "windows-2030");
    plant(".github/workflows/asan.yml", ValueOf(tools, "LINUX image"), "ubuntu:30.04");
    plant("tools/linux/Dockerfile", ValueOf(tools, "LINUX image"), "ubuntu:30.04");
    plant(".github/workflows/game-hosting.yml", ValueOf(tools, "ALL redis"), "redis:99");
    ExpectFoundAtTheEnd(CopiesThatDiffer, kReplays, "        default: \"3999\"", "3999");
    ExpectFoundAtTheEnd(CopiesThatDiffer, "CMakeLists.txt", "cmake_minimum_required(VERSION 5.0)", "5.0");
  }

  TEST(
    ToolRules,
    AVersionIsOnlyAMinimum
  )
  {
    ExpectKept(ExactVersions);
  }

  TEST(
    ToolRules,
    AVersionIsOnlyAMinimum_FindsEach
  )
  {
    const std::string part = "one exact version";
    for (const std::string line :
         {"if(NOT found_version STREQUAL \"1.2\")",
          "if(clang VERSION_LESS_EQUAL 22)",
          "if(NOT \"${revision}\" STREQUAL SCFA_PINNED)",
          "if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER 23)",
          "find_package(Python3 3.12 EXACT)"}) {
      ExpectFoundAtTheEnd(ExactVersions, "cmake/ScfaPosix.cmake", line, part);
    }
    ExpectFoundAtTheEnd(ExactVersions, "tools/linux/toolchain.sh", "if [ \"$installed\" != \"$ninja\" ]; then", part);
    ExpectFoundAtTheEnd(ExactVersions, kCheck, "        run: '[ \"$LLVM_VERSION\" = 22.1.7 ]'", part);
    ExpectFoundAtTheEnd(ExactVersions, "cmake/launch/linters/requirements.in", "ruff==0.9", part);
    ExpectFound(
      ExactVersions,
      Planted(Checkout(), "cmake/ScfaXcode.cmake", "has STREQUAL version", "has MATCHES version"),
      "cmake/ScfaXcode.cmake",
      "no longer has"
    );
  }

  TEST(
    ToolRules,
    EachRowIsKeptUpToDate
  )
  {
    ExpectKept(RowsWithGaps);
  }

  TEST(
    ToolRules,
    EachRowIsKeptUpToDate_FindsEach
  )
  {
    ExpectFoundAtTheEnd(RowsWithGaps, kTools, "scfa_tool(ALL gcc RELEASE 20\n  HELD \"tried\")", "has no FLOOR");
    ExpectFoundAtTheEnd(RowsWithGaps, kTools, "scfa_tool(ALL gcc RELEASE 20\n  FLOOR 18)", "neither NEWEST nor HELD");
    ExpectFoundAtTheEnd(
      RowsWithGaps, kTools, "scfa_tool(ALL gcc RELEASE 20\n  FLOOR ANY\n  HELD \"tried\")", "has no FLOOR"
    );
    ExpectFoundAtTheEnd(
      RowsWithGaps, kTools, "scfa_tool(ALL gcc RELEASE 20\n  FLOOR RELEASE\n  HELD \"tried\")", "has no FLOOR"
    );
    ExpectFound(
      RowsWithGaps, Planted(Checkout(), kTools, "SHA256 linux-x64 ", "SHA256 linux-x64 0"), kTools, "has the digest"
    );
    const auto without = [](const std::string& from, const std::string& to) {
      ExpectFound(RowsWithGaps, Planted(Checkout(), kTools, from, to), kTools, "neither a digest nor");
    };
    without("SIGNED 6084F3CF", "SIGNED F3CF");
    without(
      "UNCHECKED \"setup-python takes no digest, and a computer of GitHub has its Python before the job begins\"",
      "UNCHECKED \"\""
    );
    without(ValueOf(ToolsOf(Checkout()), "ALL redis"), "redis:7");
  }

  TEST(
    ToolRules,
    NobodyRunsTheFile
  )
  {
    ExpectKept(IncludesOfTheFile);
  }

  TEST(
    ToolRules,
    NobodyRunsTheFile_FindsEach
  )
  {
    ExpectFoundAtTheEnd(
      IncludesOfTheFile,
      "cmake/ScfaTools.cmake",
      "include(\"${CMAKE_CURRENT_LIST_DIR}/settings/tools.cmake\")",
      "includes"
    );
  }

  TEST(
    ToolRules,
    AChosenCommitBringsItsContainer
  )
  {
    ExpectKept(ContainersOfAnotherCommit);
  }

  TEST(
    ToolRules,
    AChosenCommitBringsItsContainer_FindsEach
  )
  {
    for (const char* const file : {kReplays, ".github/workflows/replay-parity.yml"}) {
      ExpectFound(
        ContainersOfAnotherCommit,
        Planted(Checkout(), file, "container: ${{ needs.plan.outputs.linux-image }}", "container: ubuntu:22.04"),
        file,
        "container"
      );
    }
  }
} // namespace
