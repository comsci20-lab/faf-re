// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

// The program that compiles through ccache on Windows (cmake/ScfaCompile.h), with files, a compiler and a ccache in
// memory: nothing is started and nothing is written. In the simulation an object of other code than its name says is a
// desync with every other player.

#include "Rules.h"
#include "cmake/ScfaCompile.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <format>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace
{
  using namespace scfa::compile;

  /** Files, and programs that run in memory: a compiler, whose object is what it read and how it was called, and a
   * ccache, which starts the program under test in the place of the preprocessor and of the compiler. */
  class Computer : public System
  {
  public:
    explicit Computer(
      bool windows
    )
      : mWindows(windows)
    {}

    /** Saves a file as an editor does: its times change, also when its text is an old one. */
    void Write(
      const std::string& path,
      const std::string& text
    )
    {
      File& file = mFiles[path];
      file.text = text;
      file.state = {
        {1, {std::hash<std::string>{}(path), 1}}, {static_cast<std::int64_t>(text.size()), ++mClock, 0, 0, 0}
      };
    }

    void Delete(
      const std::string& path
    )
    {
      mFiles.erase(path);
    }

    std::function<void()> whenItCompiles; // before the compiler opens the files
    std::function<void()> whenItCompiled; // after that
    int readStatus = 0;
    int compileStatus = 0;
    std::map<std::string, std::string> cache; // what ccache keeps: the objects by name
    std::string object;                       // of the last compile
    std::string printed;
    int compiles = 0;
    int skipped = 0; // the words that ccache was told to skip

    [[nodiscard]] bool IsWindows() const override
    {
      return mWindows;
    }

    FileState StateOf(
      const std::string& path
    ) override
    {
      const auto file = mFiles.find(path);
      return file == mFiles.end() ? FileState{} : file->second.state;
    }

    std::string Variable(
      const std::string& name
    ) override
    {
      return variables[name];
    }

    void SetVariable(
      const std::string& name,
      const std::string& value
    ) override
    {
      variables[name] = value;
    }

    std::string Load(
      const std::string& path
    ) override
    {
      return path == "list.d" ? mList : mNotes[path];
    }

    bool Save(
      const std::string& path,
      const std::string& bytes
    ) override
    {
      mNotes[path] = bytes;
      return true;
    }

    bool Print(
      bool,
      const std::string& text
    ) override
    {
      printed += text;
      return true;
    }

    std::string DigestOf(
      const std::function<void(const Take&)>& feed
    ) override
    {
      std::string all;
      feed([&](std::string_view bytes) {
        all += bytes;
      });
      return digestFails ? "" : std::format("{:016x}{:016x}", std::hash<std::string>{}(all), all.size());
    }

    int Run(
      const Words& command,
      bool messages,
      const Take& take
    ) override
    {
      if (std::ranges::contains(command, "-E")) {
        std::string text;
        Include(command.back(), text);
        // In two pieces, so that a line is cut.
        take(std::string_view(text).substr(0, text.size() / 2));
        take(std::string_view(text).substr(text.size() / 2));
        return readStatus;
      }
      EXPECT_TRUE(messages);
      const auto happens = [](std::function<void()>& what) {
        if (const std::function<void()> once = std::exchange(what, nullptr)) {
          once();
        }
      };
      happens(whenItCompiles);
      const int status = Run(command);
      std::string list = mWindows ? "" : "object.o:";
      for (const std::string& file : mOpened) {
        list += mWindows ? "Note: including file:  " + file + "\r\n" : " " + file;
      }
      happens(whenItCompiled);
      if (mWindows) {
        take(list + "a warning\r\n");
      } else {
        mList = list + "\n";
        take("a warning\n");
      }
      return status;
    }

    int Run(
      const Words& command
    ) override
    {
      if (command[0] == "ccache") {
        return Ccache(command);
      }
      ++compiles;
      mOpened.clear();
      std::string text;
      Include(command.back(), text);
      object = text;
      for (const std::string& word : command) {
        object += word + "\n";
      }
      return compileStatus;
    }

    std::string OwnPath() override
    {
      return mWindows ? R"(C:\tree\build\x\scfa-compile.exe)" : "/tree/build/x/scfa-compile";
    }

    std::map<std::string, std::string> variables;
    bool commandsInFiles = false; // as ccache does with a long one
    std::string compilerOnly;     // an option that ccache keeps from the preprocessor
    bool digestFails = false;

  private:
    struct File
    {
      std::string text;
      FileState state;
    };

    /** Adds the text of <path> and of what it includes: `include b.h` stands for a header, the first one that is there
     * of `first/b.h` and `b.h`. */
    void Include(
      const std::string& path,
      std::string& text
    )
    {
      mOpened.push_back(path);
      std::string named = path;
      for (std::size_t at = 0; (at = named.find('\\', at)) != std::string::npos; at += 2) {
        named.insert(at, "\\");
      }
      text += "# 1 \"" + named + "\"\n";
      std::istringstream lines(mFiles[path].text);
      for (std::string line; std::getline(lines, line);) {
        text += line + "\n";
        if (line.starts_with("include ")) {
          const std::string header = line.substr(8);
          Include(mFiles.contains("first/" + header) ? "first/" + header : header, text);
        }
      }
    }

    /** Starts the program as ccache does. */
    int Start(
      const Words& command
    )
    {
      if (!commandsInFiles) {
        return Main(*this, command);
      }
      std::string line;
      for (const std::string& word : command) {
        line += '"' + word + "\" ";
      }
      Save("cmd_args.1", line);
      return Main(*this, {"@cmd_args.1"});
    }

    int Ccache(
      const Words& command
    )
    {
      std::map<std::string, std::string> settings;
      std::size_t at = 1;
      for (; command[at].contains('='); ++at) {
        settings[command[at].substr(0, command[at].find('='))] = command[at].substr(command[at].find('=') + 1);
      }
      EXPECT_EQ(settings["prefix_command"], mWindows ? "scfa-compile.exe --compile" : "scfa-compile --compile");
      EXPECT_EQ(settings["prefix_command_cpp"], mWindows ? "scfa-compile.exe --read" : "scfa-compile --read");
      Words given;
      for (; at < command.size(); ++at) {
        if (command[at] == "--ccache-skip") {
          ++skipped;
          given.push_back(command[++at]);
        } else {
          EXPECT_FALSE(command[at].starts_with("/clang:")) << "ccache refuses " << command[at];
          given.push_back(command[at]);
        }
      }
      // What only the compiler gets, ccache does not give to the preprocessor.
      Words reading{"--read"};
      for (const std::string& word : given) {
        if (!word.starts_with("/Fo") && word != "/showIncludes" && word != "-c" && word != compilerOnly) {
          reading.push_back(word);
        }
      }
      reading.insert(reading.end() - 1, "-E");
      printed.clear();
      if (Start(reading) != 0) {
        return 1;
      }
      const std::string name = printed;
      if (const auto kept = cache.find(name); kept != cache.end()) {
        object = kept->second;
        return 0;
      }
      Words compiling{"--compile"};
      compiling.insert(compiling.end(), given.begin(), given.end());
      if (const int status = Start(compiling); status != 0) {
        return status;
      }
      cache[name] = object;
      return 0;
    }

    bool mWindows;
    std::int64_t mClock = 0;
    std::map<std::string, File> mFiles;
    std::map<std::string, std::string> mNotes;
    std::string mList;
    Words mOpened;
  };

  const char* const kSourceFile = R"(..\..\src\a.cpp)";

  /** The build of <checkout> compiles its src/a.cpp. */
  int Build(
    Computer& computer,
    const Words& options = {},
    const std::string& checkout = "C:/tree"
  )
  {
    Words words{checkout, "../..", "ccache", "direct_mode=false", "clang-cl", "/showIncludes"};
    words.push_back("-I" + checkout + "/src");
    words.insert(words.end(), options.begin(), options.end());
    words.insert(words.end(), {"/Foa.obj", "-c", checkout + "/src/a.cpp"});
    return Main(computer, words);
  }

  struct Windows final : Computer
  {
    Windows()
      : Computer(true)
    {
      Write(kSourceFile, "int a;\ninclude b.h\n");
      Write("b.h", "int b;\n");
    }
  };

  // Every case that ScfaCompile.sh is asked has the same answer here: two programs keep one rule.
  TEST(
    CompileProgram,
    KeepsWhatTheScriptKeeps
  )
  {
    std::ifstream file(rules::kSource / "tests/launch/compile-cases.txt");
    int cases = 0;
    for (std::string line; std::getline(file, line); ++cases) {
      Words part;
      std::istringstream parts(line);
      for (std::string one; std::getline(parts, one, '|');) {
        part.push_back(one);
      }
      ASSERT_EQ(part.size(), 6u) << line;
      for (const bool windows : {true, false}) {
        Computer computer(windows);
        computer.Write("a.cpp", part[1] + "\n");
        computer.variables["SCFA_COMPILE_TEXT"] = "note";
        Words options = windows ? Words{"/showIncludes", "/Foa.obj"} : Words{"-MF", "list.d", "-o", "a.o"};
        options.insert(options.end(), {"-c", "a.cpp"});
        computer.readStatus = std::stoi(part[3]);
        computer.compileStatus = std::stoi(part[4]);
        ASSERT_TRUE(Save(computer, Note{.digest = "", .given = {"clang"}, .reading = {}, .files = {}}));
        const bool read = Main(computer, {"--read", "clang", "-E", "a.cpp"}) == 0;
        if (part[1] != part[2]) {
          computer.Write("a.cpp", part[2] + "\n");
        }
        Words compile{"--compile", "clang"};
        compile.insert(compile.end(), options.begin(), options.end());
        const bool kept = read && Main(computer, compile) == 0;
        EXPECT_EQ(kept ? "kept" : "not kept", part[5]) << part[0] << (windows ? ", Windows" : ", macOS and Linux");
      }
    }
    EXPECT_GE(cases, 6);
  }

  TEST(
    CompileProgram,
    TakesAnObjectFromTheCache
  )
  {
    Windows computer;
    ASSERT_EQ(Build(computer), 0);
    const std::string first = computer.object;
    ASSERT_EQ(Build(computer), 0);
    EXPECT_EQ(computer.compiles, 1);
    EXPECT_EQ(computer.object, first);
  }

  // ccache does not look at an option behind --ccache-skip and leaves out definitions, so the digest has to have them.
  TEST(
    CompileProgram,
    EveryWordAndEveryByteCounts
  )
  {
    Windows computer;
    const Words before{"/clang:-ffp-contract=off", "-DA=1", "/O2"};
    ASSERT_EQ(Build(computer, before), 0);
    EXPECT_EQ(computer.skipped, 1);
    int compiles = 1;
    for (const Words& other :
         {Words{"/clang:-ffp-contract=fast", "-DA=1", "/O2"},
          Words{"/clang:-ffp-contract=off", "-DA=2", "/O2"},
          Words{"/clang:-ffp-contract=off", "-DA=1", "/O1"},
          Words{"-DA=1", "/O2"}}) {
      ASSERT_EQ(Build(computer, other), 0);
      EXPECT_EQ(computer.compiles, ++compiles)
        << "the object of other options was taken for " << other[0] << " " << other[1];
    }
    for (const char* const text : {"int b; // said otherwise\n", "\nint b;\n"}) {
      computer.Write("b.h", text);
      ASSERT_EQ(Build(computer, before), 0);
      EXPECT_EQ(computer.compiles, ++compiles)
        << "the debug information has the checksum and the lines of the old header";
    }
    computer.Write("first/b.h", "int c;\n"); // it now hides the other one
    ASSERT_EQ(Build(computer, before), 0);
    EXPECT_EQ(computer.compiles, ++compiles);
  }

  // ccache gives such an option to the compiler alone, so the reading of the files does not have it.
  TEST(
    CompileProgram,
    AnOptionThatOnlyTheCompilerGetsCounts
  )
  {
    Windows computer;
    ASSERT_EQ(Build(computer), 0);
    computer.compilerOnly = "/Zc:planted";
    ASSERT_EQ(Build(computer, {"/Zc:planted"}), 0);
    EXPECT_EQ(computer.compiles, 2);
  }

  // Both cases have the old text again at the second reading, as after `git stash` and `git stash pop`.
  TEST(
    CompileProgram,
    KeepsNothingWhenAFileChangedForAMoment
  )
  {
    Windows saved;
    saved.whenItCompiles = [&] {
      saved.Write("b.h", "int other;\n");
    };
    saved.whenItCompiled = [&] {
      saved.Write("b.h", "int b;\n");
    };
    ASSERT_EQ(Build(saved), 0);
    EXPECT_TRUE(saved.cache.empty());

    Windows hidden;
    hidden.whenItCompiles = [&] {
      hidden.Write("first/b.h", "int other;\n");
    };
    hidden.whenItCompiled = [&] {
      hidden.Delete("first/b.h");
    };
    ASSERT_EQ(Build(hidden), 0);
    EXPECT_TRUE(hidden.cache.empty());

    for (const Computer* const computer : {&saved, &hidden}) {
      EXPECT_TRUE(computer->object.contains("int b;"))
        << "the compiler has to run once more, on the files as they are now";
    }
  }

  TEST(
    CompileProgram,
    AnotherCheckoutFindsTheObject
  )
  {
    Windows computer;
    ASSERT_EQ(Build(computer), 0);
    ASSERT_EQ(Build(computer, {}, "D:/another one/tree"), 0);
    EXPECT_EQ(computer.compiles, 1);
    EXPECT_FALSE(computer.object.contains("tree")) << computer.object;
  }

  // The profile finds a function by the path that clang-cl got for its source, so a compile past the cache needs the
  // same one.
  TEST(
    CompileProgram,
    CompilesWithoutTheCacheInTheSameWay
  )
  {
    Windows cached;
    ASSERT_EQ(Build(cached), 0);
    for (const char* const variable :
         {"CCACHE_DISABLE", "CL", "_CL_", "CCC_OVERRIDE_OPTIONS", "CLANG_NO_DEFAULT_CONFIG"}) {
      Windows without;
      without.variables[variable] = "1";
      ASSERT_EQ(Build(without), 0);
      EXPECT_TRUE(without.cache.empty()) << variable;
      EXPECT_EQ(without.object, cached.object) << variable;
    }
    Windows broken;
    broken.digestFails = true;
    ASSERT_EQ(Build(broken), 0);
    EXPECT_TRUE(broken.cache.empty());
    EXPECT_EQ(broken.object, cached.object);
  }

  TEST(
    CompileProgram,
    KeepsNothingThatDependsOnAFileThatNobodyReads
  )
  {
    Windows computer;
    computer.Write("names.txt", "x");
    for (const char* const option :
         {"/clang:-fsanitize-ignorelist=names.txt",
          "/clang:names.txt",
          "-fprofile-use=mine.profdata",
          "-fprofile-use=C:/elsewhere/pgo/profile-12.profdata",
          "@more.rsp",
          "-fprofile-remapping-file=C:/tree/build/x/pgo/names-1.txt",
          "/clang:-mtune=native",
          "-fcoverage-mapping"}) {
      ASSERT_EQ(Build(computer, {option}), 0);
      EXPECT_TRUE(computer.cache.empty()) << option;
    }
    ASSERT_EQ(Build(computer, {"-fprofile-use=C:/tree/build/x/pgo/profile-12.profdata"}), 0);
    EXPECT_EQ(computer.cache.size(), 1u) << "the profile of the build has a name that says what is in it";
    for (const char* const line :
         {"#embed \"a\"", "const char* built = __DATE__;", "  #  embed <a>", "#/**/embed <a>"}) {
      computer.Write(kSourceFile, std::string(line) + "\n");
      ASSERT_EQ(Build(computer), 0);
      EXPECT_EQ(computer.cache.size(), 1u) << line;
    }
  }

  TEST(
    CompileProgram,
    AMistakeIsTheCompilersToTell
  )
  {
    Windows computer;
    computer.compileStatus = 3;
    EXPECT_EQ(Build(computer), 3);
    EXPECT_TRUE(computer.cache.empty());
  }

  // ccache starts the program so for a long command, and the engine's are long.
  TEST(
    CompileProgram,
    TakesALongCommandFromAFile
  )
  {
    const Words hard{"a b", R"(C:\a b\)", R"(-DX="1 2")", R"(\\x\y)", "", R"(a\"b)"};
    std::string line;
    for (const std::string& word : hard) { // as ccache writes them
      line += '"';
      std::size_t slashes = 0;
      for (const char letter : word) {
        line += letter == '"' ? std::string(slashes + 1, '\\') : "";
        slashes = letter == '\\' ? slashes + 1 : 0;
        line += letter;
      }
      line += std::string(slashes, '\\') + "\" ";
    }
    EXPECT_EQ(WordsOf(line), hard) << line;
    EXPECT_EQ(WordsOf("--compile  clang-cl \r\n -c"), (Words{"--compile", "clang-cl", "-c"}));

    Windows computer;
    computer.commandsInFiles = true;
    ASSERT_EQ(Build(computer), 0);
    ASSERT_EQ(Build(computer), 0);
    EXPECT_EQ(computer.compiles, 1);
  }
} // namespace
