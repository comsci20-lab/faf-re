// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// What the architecture tests of the launch commands and of the caches have in common.
#pragma once

#include "online/Json.h"
#include "platform/PlatformDefines.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

/**
 * A rule reads the texts of the checkout's files and lists what breaks it. No test here writes a file or starts a
 * program that writes one.
 *
 * Each rule has two tests: on the files as they are, and on a copy in memory with a defect planted in it. The second
 * shows that the rule still finds what it is there for.
 *
 * To add one: something that has to stay is a row of a Need table, two steps that have to keep their order are a row of
 * an Order table, and something that nobody may write is a row of a Never table. The defects of the rows are planted by
 * the test beside the table. Anything else is a function like the ones in the .cpp files.
 */
namespace rules
{
  /** A place that breaks a rule, told so that somebody who never saw the rule can go on. */
  struct Breach
  {
    std::string file;
    int line = 0;
    std::string what;
    std::string why;
    std::string todo;
  };
  using Breaches = std::vector<Breach>;

  /** The texts by their path from the root of the checkout, without the CR that git adds on Windows. */
  using Texts = std::map<std::string, std::string>;
  using Rule = std::function<Breaches(const Texts&)>;

  inline const std::filesystem::path kSource = SCFA_SOURCE_DIR;

  /** Adds the files of `part`, a file or a folder, whose path from the root matches `which`. */
  inline void Read(
    Texts& texts,
    const std::string& part,
    const std::regex& which = std::regex(".*")
  )
  {
    namespace fs = std::filesystem;
    const auto add = [&](const fs::path& file) {
      const std::string name = file.lexically_relative(kSource).generic_string();
      if (std::regex_match(name, which)) {
        std::ifstream in(file, std::ios::binary);
        std::string text{std::istreambuf_iterator<char>(in), {}};
        std::erase(text, '\r');
        texts[name] = std::move(text);
      }
    };
    if (fs::is_regular_file(kSource / part)) {
      add(kSource / part);
      return;
    }
    for (const auto& file : fs::recursive_directory_iterator(kSource / part)) {
      if (file.is_regular_file()) {
        add(file.path());
      }
    }
  }

  /** The files that decide how the engine is built and how its commands work, read once. */
  inline const Texts& Checkout()
  {
    static const Texts texts = [] {
      Texts all;
      for (const char* const part :
           {"cmake",
            "launch",
            "scfa",
            "scfa.cmd",
            ".github/workflows",
            ".github/actions",
            "android/app/build.gradle.kts",
            "tools/linux/Dockerfile",
            "CMakeLists.txt",
            "src/CMakeLists.txt",
            "CMakePresets.json",
            "README.md",
            "CONTRIBUTING.md",
            "docs/development/COMMANDS.md",
            "docs/reference/COMMAND-REFERENCE.md",
            "docs/development/TOOLCHAINS.md",
            ".gitattributes",
            ".gitignore",
            ".shellcheckrc",
            "ruff.toml",
            ".github/zizmor.yml",
            ".github/scripts/pr-labels.js",
            "scripts/perf/sampler64.py",
            ".github/scripts/pr-sim-impact.js",
            "tools/release/linux/scfa-launch",
            "tools/release/windows/scfa-launch.cmake"}) {
        Read(
          all,
          part,
          std::regex(
            R"((launch/.*|scfa(\.cmd)?|.*(\.(cmake|sh|txt|json|md|ya?ml|js|kts|py|toml|ps1|psd1)|/Dockerfile|/scfa-launch|\.gitattributes|\.gitignore|\.shellcheckrc)))"
          )
        );
      }
      Read(all, "tests", std::regex(R"(.*CMakeLists\.txt)"));
      for (const char* const part : {"tools", "scripts"}) {
        Read(all, part, std::regex(R"(.*\.(sh|ps1))"));
      }
      for (const auto& file : std::filesystem::directory_iterator(kSource)) {
        if (file.is_regular_file()) { // what somebody can start in the root with a double-click
          Read(all, file.path().filename().string(), std::regex(R"(.*\.(bat|cmd|command|ps1|sh))"));
        }
      }
      return all;
    }();
    return texts;
  }

  /** The number of the line at `at`. */
  /** The lines of a text, with their numbers. */
  inline std::vector<std::pair<int, std::string>> Lines(
    const std::string& text
  )
  {
    std::vector<std::pair<int, std::string>> lines;
    std::istringstream stream(text);
    for (std::string line; std::getline(stream, line);) {
      lines.emplace_back(static_cast<int>(lines.size()) + 1, line);
    }
    return lines;
  }

  inline int LineAt(
    const std::string& text,
    const std::size_t at
  )
  {
    return static_cast<int>(
             std::count(text.begin(), text.begin() + static_cast<long>(std::min(at, text.size())), '\n')
           ) +
      1;
  }

  // ---- Commands ----

  struct Word
  {
    std::string text; ///< without the quotes around it
    std::size_t begin = 0;
    std::size_t end = 0;
  };

  /** One command of a CMake file, or a whole shell script as the command `sh`. */
  struct Command
  {
    std::string file;
    std::string name;     ///< in lower case, as CMake sees it
    std::string function; ///< the function or macro around it, or ""
    int line = 0;
    std::size_t begin = 0;
    std::size_t end = 0;
    std::vector<Word> words;

    [[nodiscard]] bool Has(
      const std::regex& pattern
    ) const
    {
      return std::ranges::any_of(words, [&](const Word& word) {
        return std::regex_search(word.text, pattern);
      });
    }
    [[nodiscard]] std::string At(
      const std::size_t index
    ) const
    {
      return index < words.size() ? words[index].text : "";
    }
  };
  using Commands = std::vector<Command>;

  /** The commands of a CMake file. Comments, spaces, line breaks and quotes make no difference. */
  inline Commands ReadCMake(
    const std::string& file,
    const std::string& text
  )
  {
    Commands commands;
    std::string function;
    std::size_t at = 0;
    const std::size_t size = text.size();
    const auto bracket = [&](const std::size_t open) -> std::size_t { // the end of [==[ ... ]==], or 0
      std::size_t equals = open + 1;
      while (equals < size && text[equals] == '=') {
        ++equals;
      }
      if (equals >= size || text[equals] != '[') {
        return 0;
      }
      const std::string close = "]" + std::string(equals - open - 1, '=') + "]";
      const std::size_t end = text.find(close, equals);
      return end == std::string::npos ? size : end + close.size();
    };
    const auto skip = [&] { // spaces and comments
      while (at < size) {
        if (std::isspace(static_cast<unsigned char>(text[at])) != 0) {
          ++at;
        } else if (text[at] == '#') {
          const std::size_t end = at + 1 < size && text[at + 1] == '[' ? bracket(at + 1) : 0;
          at = end != 0 ? end : std::min(text.find('\n', at), size);
        } else {
          return;
        }
      }
    };
    for (skip(); at < size; skip()) {
      const std::size_t begin = at;
      while (at < size && (std::isalnum(static_cast<unsigned char>(text[at])) != 0 || text[at] == '_')) {
        ++at;
      }
      if (at == begin) {
        ++at; // no CMake; go on behind it
        continue;
      }
      Command command{file, text.substr(begin, at - begin), "", 0, begin, begin, {}};
      std::ranges::transform(command.name, command.name.begin(), [](const unsigned char c) {
        return static_cast<char>(std::tolower(c));
      });
      skip();
      if (at >= size || text[at] != '(') {
        continue;
      }
      ++at;
      int depth = 1;
      for (skip(); at < size; skip()) {
        const std::size_t start = at;
        if (text[at] == '(' || text[at] == ')') {
          depth += text[at] == '(' ? 1 : -1;
          ++at;
          if (depth == 0) {
            break;
          }
          continue;
        }
        if (const std::size_t end = text[at] == '[' ? bracket(at) : 0; end != 0) {
          at = end;
          command.words.push_back({text.substr(start, at - start), start, at});
          continue;
        }
        if (text[at] == '"') {
          for (++at; at < size && text[at] != '"'; ++at) {
            at += text[at] == '\\' ? 1 : 0;
          }
          command.words.push_back({text.substr(start + 1, at - start - 1), start + 1, at});
          ++at;
          continue;
        }
        while (at < size && std::isspace(static_cast<unsigned char>(text[at])) == 0 && text[at] != '(' &&
               text[at] != ')' && text[at] != '#') {
          if (text[at] == '"') { // name="a b"
            at = std::min(text.find('"', at + 1), size - 1);
          }
          at += text[at] == '\\' ? 2 : 1;
        }
        at = std::min(at, size);
        command.words.push_back({text.substr(start, at - start), start, at});
      }
      command.line = LineAt(text, begin);
      command.end = at;
      if (command.name == "function" || command.name == "macro") {
        function = command.At(0);
      } else if (command.name == "endfunction" || command.name == "endmacro") {
        function.clear();
      }
      command.function = function;
      commands.push_back(std::move(command));
    }
    return commands;
  }

  /** A shell script as one command with all its words, without comments and quotes. */
  inline Commands ReadShell(
    const std::string& file,
    const std::string& text
  )
  {
    Command all{file, "sh", "", 1, 0, text.size(), {}};
    for (std::size_t at = 0; at < text.size();) {
      if (std::isspace(static_cast<unsigned char>(text[at])) != 0) {
        ++at;
        continue;
      }
      if (text[at] == '#') {
        at = std::min(text.find('\n', at), text.size());
        continue;
      }
      const std::size_t begin = at;
      at = std::min(text.find_first_of(" \t\n", at), text.size());
      std::string word = text.substr(begin, at - begin);
      std::erase_if(word, [](const char c) {
        return c == '"' || c == '\'';
      });
      all.words.push_back({word, begin, at});
    }
    return {all};
  }

  /** The commands of the CMake files and of ScfaCompile.sh whose path matches `which`. */
  inline Commands CommandsOf(
    const Texts& texts,
    const std::string& which
  )
  {
    static std::map<std::string, Commands> read; // by path and text: the files stay the same in nearly every test
    const std::regex files(which);
    Commands all;
    for (const auto& [file, text] : texts) {
      if (!std::regex_match(file, files)) {
        continue;
      }
      const auto [found, isNew] = read.try_emplace(file + '\n' + text);
      if (isNew) {
        const bool cmake = file.ends_with(".cmake") || file.ends_with("CMakeLists.txt");
        found->second = cmake ? ReadCMake(file, text) : ReadShell(file, text);
      }
      all.insert(all.end(), found->second.begin(), found->second.end());
    }
    return all;
  }

  // ---- Presets ----

  inline constexpr const char* kPresets = "CMakePresets.json";
  inline constexpr const char* kModes = "cmake/settings/modes.cmake";

  /** The names of the commands' build and test presets. Another preset is none of these rules' business. */
  inline constexpr const char* kOurPresets =
    "(macos|linux|windows)-(arm64|x64)-(play|test|dev|debug|coverage|races|memory)";

  /** The configure presets of CMakePresets.json. */
  struct Presets
  {
    std::string text;
    scfa::online::JsonNode json;
    std::map<std::string, scfa::online::JsonNode> byName;
    std::set<std::string> launch;                       ///< those made from launch-base: the ones of scfa-re
    std::map<std::string, std::string> variables;       ///< of each switch in cmake/settings/modes.cmake
    std::map<std::string, std::set<std::string>> modes; ///< the switches that each mode turns on

    explicit Presets(
      const Texts& texts
    )
      : text(texts.at(kPresets))
    {
      if (auto parsed = scfa::online::ParseJson(text); parsed.has_value()) {
        json = std::move(*parsed);
      }
      if (const auto* const all = json.Get("configurePresets")) {
        for (const auto& preset : all->items) {
          byName[preset.String("name")] = preset;
        }
      }
      for (const auto& [name, preset] : byName) {
        if (std::ranges::contains(MadeOf(name), "launch-base")) {
          launch.insert(name);
        }
      }
      const std::string& settings = texts.at(kModes);
      static const std::regex aSwitch(R"rule(\nscfa_switch\((\w+) (\w+|"") ")rule");
      for (std::sregex_iterator each(settings.begin(), settings.end(), aSwitch), end; each != end; ++each) {
        variables[(*each)[1].str()] = (*each)[2].str();
      }
      static const std::regex aMode(R"rule(\nscfa_mode\((\w+) \w+ "[^"]*"([A-Z_ ]*)\))rule");
      for (std::sregex_iterator each(settings.begin(), settings.end(), aMode), end; each != end; ++each) {
        std::istringstream words((*each)[2].str());
        for (std::string word; words >> word;) {
          modes[(*each)[1].str()].insert(word);
        }
      }
    }

    /** The preset and those that it inherits, in the order in which CMake takes a value. */
    [[nodiscard]] std::vector<std::string> MadeOf(
      const std::string& name
    ) const
    {
      std::vector<std::string> all{name};
      const auto preset = byName.find(name);
      const auto* const parents = preset == byName.end() ? nullptr : preset->second.Get("inherits");
      if (parents != nullptr) {
        std::vector<std::string> names{parents->text};
        if (!parents->items.empty()) {
          names.clear();
          for (const auto& parent : parents->items) {
            names.push_back(parent.text);
          }
        }
        for (const std::string& parent : names) {
          const auto more = MadeOf(parent);
          all.insert(all.end(), more.begin(), more.end());
        }
      }
      return all;
    }

    /** The value that `name` gives a variable of CMake, "" when none. */
    [[nodiscard]] std::string Value(
      const std::string& name,
      const std::string& variable
    ) const
    {
      for (const std::string& each : MadeOf(name)) {
        const auto preset = byName.find(each);
        const auto* const variables = preset == byName.end() ? nullptr : preset->second.Get("cacheVariables");
        if (variables != nullptr && variables->Get(variable) != nullptr) {
          return variables->String(variable);
        }
      }
      return "";
    }

    /** Whether a build with the preset has a switch of cmake/settings/modes.cmake on: by itself, or by its mode. */
    [[nodiscard]] bool On(
      const std::string& name,
      const std::string& what
    ) const
    {
      const auto variable = variables.find(what);
      const std::string own = variable == variables.end() ? "" : Value(name, variable->second);
      const auto mode = modes.find(Value(name, "SCFA_MODE"));
      return own.empty() ? mode != modes.end() && mode->second.contains(what) : own == "ON";
    }

    [[nodiscard]] int LineOf(
      const std::string& name
    ) const
    {
      return LineAt(text, text.find("\"" + name + "\""));
    }
  };

  // ---- Rules that are alike ----

  /** Something that has to be there: a command of `file` that has all these words. */
  struct Need
  {
    const char* file;
    const char* function; ///< around it, or "" for anywhere
    const char* command;
    std::vector<std::string> words; ///< a `*` at an end stands for any text
    const char* why;                ///< what breaks without it
  };

  /** The word without its stars. */
  inline std::string Core(
    std::string word
  )
  {
    if (word.starts_with('*')) {
      word.erase(0, 1);
    }
    if (word.ends_with('*')) {
      word.pop_back();
    }
    return word;
  }

  inline bool Matches(
    const std::string& word,
    const std::string& pattern
  )
  {
    const std::string core = Core(pattern);
    const bool begin = pattern.starts_with('*');
    const bool end = pattern.size() > 1 && pattern.ends_with('*');
    if (begin && end) {
      return word.contains(core);
    }
    return begin ? word.ends_with(core) : end ? word.starts_with(core) : word == core;
  }

  /** The command that has most of what `need` wants, and the first word that it lacks, "" when it lacks none. */
  inline std::pair<Command, std::string> Look(
    const Texts& texts,
    const Need& need
  )
  {
    std::string name = need.file;
    std::pair<Command, std::string> best{{name, "", "", 0, 0, 0, {}}, need.words.empty() ? "" : need.words.front()};
    std::ptrdiff_t most = -1;
    for (const auto& [file, text] : texts) {
      if (file != name) {
        continue;
      }
      for (const Command& command : CommandsOf({{file, text}}, ".*")) {
        if (command.name != need.command || (*need.function != 0 && command.function != need.function)) {
          continue;
        }
        const auto lacks = [&](const std::string& pattern) {
          return std::ranges::none_of(command.words, [&](const Word& word) {
            return Matches(word.text, pattern);
          });
        };
        const auto missing = std::ranges::find_if(need.words, lacks);
        const std::ptrdiff_t has = std::ranges::count_if(need.words, std::not_fn(lacks));
        if (has > most) {
          most = has;
          best = {command, missing == need.words.end() ? "" : *missing};
        }
      }
    }
    if (most < 0) {
      best.second = "the command " + std::string(need.command);
    }
    return best;
  }

  inline Breaches Missing(
    const Texts& texts,
    const std::vector<Need>& needs
  )
  {
    Breaches breaches;
    for (const Need& need : needs) {
      if (const auto [command, missing] = Look(texts, need); !missing.empty()) {
        const std::string place = *need.function != 0 ? std::string(" of ") + need.function : "";
        breaches.push_back(
          {need.file,
           command.line,
           std::string(need.command) + "(...)" + place + " has no " + missing,
           need.why,
           "Put it back. If the file does the same in another way now, change the row in tests/launch that asks for it"}
        );
      }
    }
    return breaches;
  }

  /** Something that must not be there: a command with a word like this, outside of the places that may. */
  struct Never
  {
    const char* files;
    const char* command; ///< pattern of its name
    const char* word;    ///< pattern that is searched in all words, joined with one space
    const char* allowed; ///< pattern of "<file> <function>", or ""
    const char* why;
    const char* todo;
    const char* planted; ///< a command that breaks it
  };

  inline std::string Line(
    const Command& command
  )
  {
    std::string line;
    for (const Word& word : command.words) {
      line += (line.empty() ? "" : " ") + word.text;
    }
    return line;
  }

  inline Breaches Found(
    const Texts& texts,
    const std::vector<Never>& nevers
  )
  {
    Breaches breaches;
    for (const Never& never : nevers) {
      const std::regex name(never.command);
      const std::regex word(never.word);
      const std::regex allowed(never.allowed);
      for (const Command& command : CommandsOf(texts, never.files)) {
        if (!std::regex_match(command.name, name) || std::regex_match(command.file + " " + command.function, allowed)) {
          continue;
        }
        const std::string line = Line(command);
        if (std::smatch match; std::regex_search(line, match, word)) {
          breaches.push_back(
            {command.file, command.line, command.name + "(... " + match.str() + " ...)", never.why, never.todo}
          );
        }
      }
    }
    return breaches;
  }

  /** Two commands of one function of which the first has to come before the second. */
  struct Order
  {
    const char* file;
    const char* function;
    const char* first; ///< pattern of "<command> <words>"
    const char* then;
    const char* why;
  };

  /** The first command of the function that matches, or null. */
  inline const Command* FindCommand(
    const Commands& commands,
    const std::string& function,
    const std::string& pattern
  )
  {
    const std::regex wanted(pattern);
    const auto found = std::ranges::find_if(commands, [&](const Command& command) {
      return command.function == function && std::regex_search(command.name + " " + Line(command), wanted);
    });
    return found == commands.end() ? nullptr : &*found;
  }

  inline Breaches OutOfOrder(
    const Texts& texts,
    const std::vector<Order>& orders
  )
  {
    Breaches breaches;
    for (const Order& order : orders) {
      const auto text = texts.find(order.file);
      const Commands commands = text == texts.end() ? Commands{} : ReadCMake(order.file, text->second);
      const Command* const first = FindCommand(commands, order.function, order.first);
      const Command* const then = FindCommand(commands, order.function, order.then);
      if (first == nullptr || then == nullptr || first->begin > then->begin) {
        const std::string missing = first == nullptr ? order.first : then == nullptr ? order.then : "";
        breaches.push_back(
          {order.file,
           then != nullptr      ? then->line
             : first != nullptr ? first->line
                                : 1,
           std::string(order.function) + ": " +
             (missing.empty() ? std::string(order.first) + " comes after " + order.then : "no command " + missing),
           order.why,
           "Put them in this order: " + std::string(order.first) + ", then " + order.then +
             ". If the file does the same in another way now, change the row in tests/launch that asks for it"}
        );
      }
    }
    return breaches;
  }

  // ---- The two tests of a rule ----

  inline std::string Tell(
    const Breaches& breaches
  )
  {
    std::string text;
    for (const Breach& breach : breaches) {
      text += breach.file + ":" + std::to_string(breach.line) + ": " + breach.what +
        "\n  Why it matters: " + breach.why + ".\n  What to do: " + breach.todo + ".\n";
    }
    return text;
  }

  /** The files as they are keep the rule. */
  inline void ExpectKept(
    const Rule& rule
  )
  {
    const Breaches breaches = rule(Checkout());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  /** `texts` with `from` replaced in `file`; fails when it is not there, because then nothing would be planted. */
  inline Texts Planted(
    Texts texts,
    const std::string& file,
    const std::string& from,
    const std::string& to
  )
  {
    std::string& text = texts[file];
    const std::size_t at = from.empty() ? text.size() : text.find(from);
    if (at == std::string::npos) {
      ADD_FAILURE() << file << " has no longer the text in which this test plants its defect: " << from;
      return texts;
    }
    text.replace(at, from.size(), to);
    return texts;
  }

  /** The rule finds the defect: a breach in `file` that names `part`. */
  inline void ExpectFound(
    const Rule& rule,
    const Texts& planted,
    const std::string& file,
    const std::string& part
  )
  {
    const Breaches breaches = rule(planted);
    EXPECT_TRUE(
      std::ranges::any_of(
        breaches,
        [&](const Breach& breach) {
      return breach.file == file && breach.what.contains(part);
    }
      )
    ) << "nothing about "
      << part << " in " << file << ", only:\n"
      << Tell(breaches);
  }

  /** Takes each word of each row out of the files, one at a time: the row must miss it. */
  inline void ExpectEveryWordCounts(
    const std::vector<Need>& needs
  )
  {
    for (const Need& need : needs) {
      for (const std::string& pattern : need.words) {
        SCOPED_TRACE(std::string(need.file) + " " + need.function + " " + pattern);
        Texts texts{{need.file, Checkout().at(need.file)}};
        for (auto found = Look(texts, need); found.second.empty(); found = Look(texts, need)) {
          const auto word = std::ranges::find_if(found.first.words, [&](const Word& one) {
            return Matches(one.text, pattern);
          });
          const std::string core = Core(pattern);
          std::string& text = texts[need.file];
          const std::size_t at = text.find(core, word->begin);
          if (at == std::string::npos) {
            text.erase(word->begin, word->end - word->begin); // a script's word with quotes in it
          } else {
            text.erase(at, core.size());
          }
        }
        EXPECT_FALSE(Missing(texts, {need}).empty());
      }
    }
  }

  /** Moves the first command of each row behind the second, and then leaves it out. */
  inline void ExpectEveryOrderCounts(
    const std::vector<Order>& orders
  )
  {
    for (const Order& order : orders) {
      SCOPED_TRACE(std::string(order.file) + " " + order.function + " " + order.first);
      const std::string& text = Checkout().at(order.file);
      const Commands commands = ReadCMake(order.file, text);
      const Command* const first = FindCommand(commands, order.function, order.first);
      const Command* const then = FindCommand(commands, order.function, order.then);
      if (first == nullptr || then == nullptr || first->begin > then->begin) {
        ADD_FAILURE() << "the file does not keep this order";
        continue;
      }
      const std::string moved = text.substr(first->begin, first->end - first->begin);
      std::string later = text;
      later.insert(then->end, "\n" + moved + "\n").erase(first->begin, moved.size());
      EXPECT_FALSE(OutOfOrder({{order.file, later}}, {order}).empty());
      std::string without = text;
      for (Commands left = commands; const Command* const one = FindCommand(left, order.function, order.first);) {
        without.erase(one->begin, one->end - one->begin);
        left = ReadCMake(order.file, without);
      }
      EXPECT_FALSE(OutOfOrder({{order.file, without}}, {order}).empty());
    }
  }

  /** Plants the defect of each row. */
  inline void ExpectEachIsFound(
    const std::vector<Never>& nevers,
    const std::string& file
  )
  {
    for (const Never& never : nevers) {
      SCOPED_TRACE(never.planted);
      const Texts one{{file, Checkout().at(file) + "\n" + never.planted + "\n"}};
      EXPECT_FALSE(Found(one, {never}).empty());
    }
  }

  // ---- Scripts that only read and print ----

  /** What a program prints, its errors included. A failure is said at the end. */
  inline std::string Output(
    const std::string& command
  )
  {
#if SCFA_PLATFORM_WINDOWS
    std::FILE* const program = _popen(("\"" + command + " 2>&1\"").c_str(), "r"); // cmd.exe takes off the outer quotes
#else
    std::FILE* const program = popen((command + " 2>&1").c_str(), "r");
#endif
    std::string text;
    if (program != nullptr) {
      char part[4096];
      while (const std::size_t size = std::fread(part, 1, sizeof part, program)) {
        text.append(part, size);
      }
#if SCFA_PLATFORM_WINDOWS
      const int status = _pclose(program);
#else
      const int status = pclose(program);
#endif
      if (status != 0) { // else a test that looks for some words would take the start of a failure for a success
        text += "\n(it ended with a failure)\n";
      }
    } else {
      text = "(it did not start)";
    }
    std::erase(text, '\r');
    return text;
  }

  /** What `cmake <arguments>` prints. A home that does not exist shows that the script needs none. */
  inline std::string Prints(
    const std::string& arguments
  )
  {
#if SCFA_PLATFORM_WINDOWS
    return Output("\"" SCFA_TEST_CMAKE "\" " + arguments);
#else
    // Without the settings of whoever runs it, but with git's own: in a container git reads a checkout of another user
    // only when they name it (safe.directory), and `package` asks git for the version.
    return Output(R"(GIT_CONFIG_GLOBAL="$HOME/.gitconfig" HOME=/nonexistent ")" SCFA_TEST_CMAKE "\" " + arguments);
#endif
  }
} // namespace rules
