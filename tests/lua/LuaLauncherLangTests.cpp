// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The launcher's own text in the player's language (data/scfa/modules/lua/ui/launcher/lang.lua, issue #791): a text
// shows in the game's language or else in English, counts take the language's plural forms, capitals cover Cyrillic
// and accented letters, and every text the launcher's Lua gives T, N, Mark or Clicks has its Russian translation with
// the same format specifiers.

#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <vector>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  namespace fs = std::filesystem;

  std::string ReadFile(
    const fs::path& path
  )
  {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  /** One text given to a lookup, with where it stands. */
  struct Use
  {
    std::string text;
    std::string where;
    bool clicks = false; // given to Theme.Clicks: its tap spelling is looked up on a touch screen
  };

  /**
   * Reads the Lua source of one file for the calls T(...), Mark(...), Clicks(...) and N(count, one, other): their
   * literal texts (pieces joined by `..`), skipping comments. A first argument that starts as a literal and goes on
   * as something else is reported, as its text can't be in any table.
   */
  class Scanner
  {
  public:
    Scanner(
      const std::string& source,
      std::string file
    )
      : mSource(source)
      , mFile(std::move(file))
    {}

    void Run(
      std::vector<Use>& uses,
      std::vector<std::string>& problems
    )
    {
      while (mAt < mSource.size()) {
        const char c = mSource[mAt];
        if (StartsWith("--")) {
          SkipComment();
        } else if (c == '\'' || c == '"' || StartsWith("[[")) {
          (void)ReadString();
        } else if (IsName(c) && (mAt == 0 || !IsName(mSource[mAt - 1]))) {
          const std::size_t start = mAt;
          while (mAt < mSource.size() && IsName(mSource[mAt])) {
            ++mAt;
          }
          const std::string name = mSource.substr(start, mAt - start);
          if (name == "T" || name == "Mark" || name == "Clicks" || name == "N") {
            Call(name, uses, problems);
          }
        } else {
          ++mAt;
        }
      }
    }

  private:
    static bool IsName(
      const char c
    )
    {
      return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    }

    bool StartsWith(
      const char* text
    ) const
    {
      return mSource.compare(mAt, std::char_traits<char>::length(text), text) == 0;
    }

    int Line() const
    {
      int line = 1;
      for (std::size_t i = 0; i < mAt && i < mSource.size(); ++i) {
        line += mSource[i] == '\n' ? 1 : 0;
      }
      return line;
    }

    void SkipSpace()
    {
      while (mAt < mSource.size()) {
        if (mSource[mAt] == ' ' || mSource[mAt] == '\t' || mSource[mAt] == '\r' || mSource[mAt] == '\n') {
          ++mAt;
        } else if (StartsWith("--")) {
          SkipComment();
        } else {
          return;
        }
      }
    }

    void SkipComment()
    {
      mAt += 2;
      if (StartsWith("[[")) {
        const std::size_t end = mSource.find("]]", mAt);
        mAt = end == std::string::npos ? mSource.size() : end + 2;
        return;
      }
      while (mAt < mSource.size() && mSource[mAt] != '\n') {
        ++mAt;
      }
    }

    /** The string literal at mAt, its escapes read; mAt past it. */
    std::string ReadString()
    {
      std::string text;
      if (StartsWith("[[")) {
        const std::size_t end = mSource.find("]]", mAt + 2);
        text = mSource.substr(mAt + 2, end - mAt - 2);
        mAt = end + 2;
        return text;
      }
      const char quote = mSource[mAt++];
      while (mAt < mSource.size() && mSource[mAt] != quote) {
        char c = mSource[mAt++];
        if (c == '\\' && mAt < mSource.size()) {
          const char e = mSource[mAt++];
          c = e == 'n' ? '\n' : e == 't' ? '\t' : e;
        }
        text += c;
      }
      ++mAt;
      return text;
    }

    bool AtString() const
    {
      return mAt < mSource.size() && (mSource[mAt] == '\'' || mSource[mAt] == '"' || StartsWith("[["));
    }

    /** Literal pieces joined by `..`, ending at `,` or `)`; nothing when the argument isn't a literal. */
    std::optional<std::string> Literal(
      std::vector<std::string>& problems,
      const std::string& call
    )
    {
      SkipSpace();
      if (!AtString()) {
        return std::nullopt;
      }
      std::string text = ReadString();
      for (;;) {
        SkipSpace();
        if (StartsWith("..")) {
          mAt += 2;
          SkipSpace();
          if (!AtString()) {
            problems.push_back(
              mFile + ":" + std::to_string(Line()) + ": " + call + "('" + text +
              "' .. ...) joins a text with a value: give the value as an argument"
            );
            return std::nullopt;
          }
          text += ReadString();
          continue;
        }
        if (mAt < mSource.size() && (mSource[mAt] == ',' || mSource[mAt] == ')')) {
          return text;
        }
        problems.push_back(
          mFile + ":" + std::to_string(Line()) + ": " + call + "('" + text + "' ...) goes on past its text"
        );
        return std::nullopt;
      }
    }

    /** Skips one argument (to its `,` or the call's `)`), strings and nested brackets included. */
    void SkipArgument()
    {
      int depth = 0;
      while (mAt < mSource.size()) {
        const char c = mSource[mAt];
        if (StartsWith("--")) {
          SkipComment();
        } else if (c == '\'' || c == '"' || StartsWith("[[")) {
          (void)ReadString();
        } else if (c == '(' || c == '{' || c == '[') {
          ++depth;
          ++mAt;
        } else if (c == ')' || c == '}' || c == ']') {
          if (depth == 0) {
            return;
          }
          --depth;
          ++mAt;
        } else if (c == ',' && depth == 0) {
          return;
        } else {
          ++mAt;
        }
      }
    }

    void Call(
      const std::string& name,
      std::vector<Use>& uses,
      std::vector<std::string>& problems
    )
    {
      SkipSpace();
      if (mAt >= mSource.size() || mSource[mAt] != '(') {
        return;
      }
      ++mAt;
      const std::string where = mFile + ":" + std::to_string(Line());
      if (name == "N") {
        SkipArgument();
        if (mAt >= mSource.size() || mSource[mAt] != ',') {
          return;
        }
        ++mAt;
        const auto one = Literal(problems, name);
        if (!one || mSource[mAt] != ',') {
          return;
        }
        ++mAt;
        const auto other = Literal(problems, name);
        if (other) {
          uses.push_back({"\x01" + *one, where});
          uses.push_back({*other, where});
        }
        return;
      }
      const auto text = Literal(problems, name);
      if (text) {
        uses.push_back({*text, where, name == "Clicks"});
      }
    }

    const std::string& mSource;
    std::string mFile;
    std::size_t mAt = 0;
  };

  /** The % specifiers of a format, in order ("%d", "%s", "%.1f"); "%%" is none. */
  std::vector<std::string> Specifiers(
    const std::string& text
  )
  {
    std::vector<std::string> found;
    for (std::size_t i = 0; i < text.size(); ++i) {
      if (text[i] != '%') {
        continue;
      }
      if (i + 1 < text.size() && text[i + 1] == '%') {
        ++i;
        continue;
      }
      std::size_t end = i + 1;
      while (end < text.size() && std::string("-+ #0123456789.").find(text[end]) != std::string::npos) {
        ++end;
      }
      if (end < text.size()) {
        found.push_back(text.substr(i, end - i + 1));
      }
      i = end;
    }
    return found;
  }

  /** `text` with Theme.Clicks's touch spelling: click becomes tap. */
  std::string Taps(
    std::string text
  )
  {
    for (const auto& [from, to] : {std::pair<std::string, std::string>{"click", "tap"}, {"Click", "Tap"}}) {
      for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) {
        text.replace(at, from.size(), to);
      }
    }
    return text;
  }

  class LuaLauncherLang : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const fs::path dir(SCFA_LAUNCHER_LUA_DIR);
      const std::string ru = ReadFile(dir / "lang" / "ru.lua");
      const std::string lang = ReadFile(dir / "lang.lua");
      ASSERT_FALSE(ru.empty());
      ASSERT_FALSE(lang.empty());
      // The Russian table as import makes it: a module of its own globals.
      state.GetGlobals().SetString("ruSource", ru.c_str());
      Run(
        "ruModule = {} setmetatable(ruModule, { __index = _G }) "
        "local chunk = assert(loadstring(ruSource, 'ru.lua')) "
        "setfenv(chunk, ruModule) chunk() "
        "imports = {} "
        "function import(path) table.insert(imports, path) "
        "  if path == '/scfa/modules/lua/ui/launcher/lang/ru.lua' then return ruModule end "
        "  error('unexpected import ' .. path) end"
      );
      Run(lang);
    }
  };

  TEST_F(
    LuaLauncherLang,
    TextsShowInTheGameLanguageElseEnglish
  )
  {
    Run("__language = nil");
    EXPECT_EQ(Str("return Language()"), "us");
    EXPECT_EQ(Str("return T('Start sharing')"), "Start sharing");
    Run("__language = 'RU'");
    EXPECT_EQ(Str("return Language()"), "ru");
    EXPECT_EQ(Str("return T('Start sharing')"), "Начать раздачу");
    EXPECT_EQ(Str("return T('A text no table has')"), "A text no table has");
    EXPECT_EQ(Str("return T('Use %s', 'Hotbuild')"), "Выбрать «Hotbuild»");
    // A language with no table: English, and its table isn't looked for again.
    Run("__language = 'de'");
    EXPECT_EQ(Str("return T('Use %s', 'Hotbuild')"), "Use Hotbuild");
    EXPECT_EQ(Num("return table.getn(imports)"), 1.0);
    EXPECT_EQ(Str("return Mark('Hotbuild')"), "Hotbuild");
  }

  TEST_F(
    LuaLauncherLang,
    CountsTakeTheLanguagesPluralForms
  )
  {
    Run("__language = 'us'");
    EXPECT_EQ(Str("return N(1, '%d file, %s', '%d files, %s', '2 MB')"), "1 file, 2 MB");
    EXPECT_EQ(Str("return N(3, '%d file, %s', '%d files, %s', '2 MB')"), "3 files, 2 MB");
    Run("__language = 'ru'");
    const std::pair<int, const char*> forms[] = {
      {1, "1 файл"},
      {2, "2 файла"},
      {4, "4 файла"},
      {5, "5 файлов"},
      {11, "11 файлов"},
      {12, "12 файлов"},
      {14, "14 файлов"},
      {21, "21 файл"},
      {22, "22 файла"},
      {25, "25 файлов"},
      {0, "0 файлов"},
      {111, "111 файлов"},
      {101, "101 файл"},
    };
    for (const auto& [count, text] : forms) {
      EXPECT_EQ(
        Str("return N(" + std::to_string(count) + ", '%d file, %s', '%d files, %s', 'x')"), std::string(text) + ", x"
      ) << count;
    }
  }

  TEST_F(
    LuaLauncherLang,
    CapitalsCoverCyrillicAndAccentedLetters
  )
  {
    EXPECT_EQ(Str("return Upper('start sharing')"), "START SHARING");
    EXPECT_EQ(Str("return Upper('начать раздачу: ёж, щи, ячейка')"), "НАЧАТЬ РАЗДАЧУ: ЁЖ, ЩИ, ЯЧЕЙКА");
    EXPECT_EQ(Str("return Upper('абвгдежзийклмнопрстуфхцчшщъыьэюя')"), "АБВГДЕЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ");
    EXPECT_EQ(Str("return Upper('ПРЕСЕТ уже')"), "ПРЕСЕТ УЖЕ");
    EXPECT_EQ(Str("return Upper('été, über, ÷ ÿ')"), "ÉTÉ, ÜBER, ÷ ÿ");
    EXPECT_EQ(Num("return table.getn(Characters('Привет, é!'))"), 10.0);
    EXPECT_EQ(Str("return table.concat(Characters('Шаг'), ' ')"), "Ш а г");
  }

  TEST_F(
    LuaLauncherLang,
    EveryLauncherTextHasItsRussianTranslation
  )
  {
    // The launcher's folder and its siblings under data/scfa/modules/lua/ui, which use the launcher's theme.
    const fs::path ui = fs::path(SCFA_LAUNCHER_LUA_DIR).parent_path();
    std::vector<Use> uses;
    std::vector<std::string> problems;
    std::size_t files = 0;
    for (const auto& entry : fs::recursive_directory_iterator(ui)) {
      if (
        !entry.is_regular_file() || entry.path().extension() != ".lua" ||
        entry.path().parent_path().filename() == "lang"
      ) {
        continue;
      }
      ++files;
      const std::string source = ReadFile(entry.path());
      Scanner(source, fs::relative(entry.path(), ui).generic_string()).Run(uses, problems);
    }
    EXPECT_GT(files, 30u);
    EXPECT_GT(uses.size(), 100u);
    for (const auto& problem : problems) {
      ADD_FAILURE() << problem;
    }

    // The Russian table's keys and the specifiers of each of its forms.
    Run("keys = {} for key in ruModule.Strings do table.insert(keys, key) end");
    std::map<std::string, std::vector<std::string>> table;
    const int count = static_cast<int>(Num("return table.getn(keys)"));
    for (int i = 1; i <= count; ++i) {
      const std::string index = std::to_string(i);
      const std::string key = Str("return keys[" + index + "]");
      std::vector<std::string>& forms = table[key];
      if (Bool("return type(ruModule.Strings[keys[" + index + "]]) == 'table'")) {
        EXPECT_EQ(Num("return table.getn(ruModule.Strings[keys[" + index + "]])"), 3.0) << key;
        for (int form = 1; form <= 3; ++form) {
          forms.push_back(Str("return ruModule.Strings[keys[" + index + "]][" + std::to_string(form) + "] or ''"));
        }
      } else {
        forms.push_back(Str("return ruModule.Strings[keys[" + index + "]]"));
      }
    }

    std::set<std::string> checked;
    for (const auto& use : uses) {
      if (use.text.starts_with("\x01")) {
        continue; // N's singular, which the plural's forms cover
      }
      std::vector<std::string> spellings{use.text};
      if (use.clicks && Taps(use.text) != use.text) {
        spellings.push_back(Taps(use.text));
      }
      for (const auto& text : spellings) {
        if (!checked.insert(text).second) {
          continue;
        }
        const auto found = table.find(text);
        if (found == table.end()) {
          ADD_FAILURE() << use.where << ": no Russian for \"" << text << "\"";
          continue;
        }
        for (const auto& form : found->second) {
          EXPECT_EQ(Specifiers(form), Specifiers(text)) << use.where << ": \"" << text << "\" -> \"" << form << "\"";
        }
      }
    }
  }

  TEST_F(
    LuaLauncherLang,
    AnActionKeptForLaterIsNamedByItsMethodNotItsText
  )
  {
    // An action kept for after the menu battle (battle.lua Leave) or after the game files check (updates.lua
    // BeforeMatch) is looked up later as a launcher method (self[kept.method], launcher[after.method]), so a
    // translated name finds nothing and the action is dropped in that language.
    const fs::path launcherDir(SCFA_LAUNCHER_LUA_DIR);
    const std::string launcher = ReadFile(launcherDir / "launcher.lua");
    std::set<std::string> methods;
    const std::regex method(R"(function Launcher:(\w+)\()");
    for (auto it = std::sregex_iterator(launcher.begin(), launcher.end(), method); it != std::sregex_iterator(); ++it) {
      methods.insert((*it)[1].str());
    }
    ASSERT_TRUE(methods.contains("ResumeAfterBattle"));
    const std::regex kept(R"((?:Battle\.Leave\(|battle\.lua'\)\.Leave\(|BeforeMatch\(\{ *method *= *)([^,)}]*))");
    int calls = 0;
    for (const auto& entry : fs::recursive_directory_iterator(launcherDir.parent_path())) {
      if (entry.path().extension() != ".lua") {
        continue;
      }
      const std::string source = ReadFile(entry.path());
      for (auto it = std::sregex_iterator(source.begin(), source.end(), kept); it != std::sregex_iterator(); ++it) {
        ++calls;
        const std::string name = (*it)[1].str();
        const std::string where = entry.path().filename().string() + ": " + (*it)[0].str();
        EXPECT_TRUE(name.size() > 2 && name.front() == '\'' && name.back() == '\'') << where;
        if (name.size() > 2) {
          EXPECT_TRUE(methods.contains(name.substr(1, name.size() - 2))) << where;
        }
      }
    }
    EXPECT_GE(calls, 13);
  }
} // namespace
