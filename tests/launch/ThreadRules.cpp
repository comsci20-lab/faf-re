// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * A static object that owns a thread is never destroyed: it has `[[clang::no_destroy]]`.
 *
 * At its end a program destroys its static objects, and the destructor of such a one waits for its thread. On Windows
 * exit() holds a lock of the C library meanwhile, and a thread that comes to a function's static object for the first
 * time needs the same lock. Then both wait for ever: the game or a test has done its work, and its process stays. It
 * happens by chance, when the thread has only just begun. The system ends the threads and takes the memory anyway.
 *
 * An object whose destructor has work to do is stopped before the end instead, by a function that the program calls and
 * that the comment above the object names:
 *
 *     // Stopped before the end by `ONLINE_Shutdown`.
 *
 * Or it is joined at the end, and its threads come to no such object, because the thread that starts them hands over
 * all that they need. The comment gives the call that makes it and the call that takes it, and both have to stand in
 * the code of the file:
 *
 *     // On Windows its threads build no static object: `PlacementFor(role)`, `Place(placement);`.
 *
 * That is not enough for a thread that still has a job when the program ends: the job may come to such a static object.
 *
 * The function that stops an object is not one that is given to atexit: exit() calls it under the same lock. A fault
 * that is known and not cured yet has the link of its issue there.
 *
 * The rule reads the text of src. It follows members by the name of their class, in the same file, in a header that the
 * file includes, or where only one class has the name. A pointer or a reference owns nothing. It does not
 * follow base classes, nor `Type name(...)` outside of a function, which looks like the declaration of one.
 */

#include "Rules.h"

#include <algorithm>
#include <map>
#include <set>
#include <string_view>

using namespace rules;

namespace
{
  struct Token
  {
    std::string text;
    int line = 0;
  };

  /** The names and signs of a C++ text without comments, literals and lines of the preprocessor. */
  std::vector<Token> Tokens(
    const std::string& text
  )
  {
    std::vector<Token> tokens;
    int line = 1;
    bool first = true; // on its line
    const auto word = [](const char letter) {
      return std::isalnum(static_cast<unsigned char>(letter)) != 0 || letter == '_';
    };
    for (std::size_t at = 0; at < text.size();) {
      const char sign = text[at];
      std::size_t end = at + 1;
      if (sign == '\n') {
        first = true;
        ++line;
        ++at;
        continue;
      }
      if (std::isspace(static_cast<unsigned char>(sign)) != 0) {
        ++at;
        continue;
      }
      if (text.compare(at, 2, "//") == 0) {
        end = text.find('\n', at);
      } else if (text.compare(at, 2, "/*") == 0) {
        end = text.find("*/", at + 2);
        end += end == std::string::npos ? 0 : 2;
      } else if (sign == '#' && first) {
        do {
          end = text.find('\n', end + 1);
        } while (end != std::string::npos && text[end - 1] == '\\');
      } else if (text.compare(at, 2, "R\"") == 0) {
        const std::size_t open = text.find('(', at);
        end = open == std::string::npos ? open : text.find(")" + text.substr(at + 2, open - at - 2) + "\"", open);
        end += end == std::string::npos ? 0 : open - at;
      } else if (sign == '"' || (sign == '\'' && (at == 0 || !word(text[at - 1])))) { // not the ' in 1'000
        while (end < text.size() && text[end] != sign && text[end] != '\n') {
          end += text[end] == '\\' ? 2 : 1;
        }
        ++end;
      } else {
        while (word(sign) && end < text.size() && word(text[end])) {
          ++end;
        }
        tokens.push_back({text.substr(at, end - at), line});
      }
      first = false;
      end = std::min(end, text.size());
      line += static_cast<int>(std::count(
        text.begin() + static_cast<std::ptrdiff_t>(at), text.begin() + static_cast<std::ptrdiff_t>(end), '\n'
      ));
      at = end;
    }
    return tokens;
  }

  /** `Type name` as it stands in a class, in a namespace or, with `static`, in a function. */
  struct Declaration
  {
    std::vector<std::string> types; ///< the names in its type
    std::string name;
    int line = 0;
    bool kept = false; ///< has no_destroy
  };

  struct Class
  {
    std::string file;
    std::vector<Declaration> members;
  };

  struct Code
  {
    std::multimap<std::string, Class> classes; ///< by name, a nested one that is defined outside as `Outer::Inner`
    std::map<std::string, std::vector<Declaration>> statics; ///< by file
    std::map<std::string, std::set<std::string>> includes;   ///< by file, the names of the headers without folders
  };

  /** Reads a declaration, the tokens before its `=`, `{`, `(` or `;`. `types` stays empty when it owns nothing. */
  Declaration ReadDeclaration(
    const std::vector<Token>& tokens
  )
  {
    Declaration read;
    static const std::set<std::string> words = {
      "static", "inline", "const", "constinit", "constexpr", "mutable", "public", "private", "protected"
    };
    static const std::set<std::string> others = {
      "using",
      "typedef",
      "friend",
      "return",
      "extern",
      "weak_ptr",
      "enum",
      "class",
      "struct",
      "operator",
      "thread_local"
    };
    int attribute = 0;
    int colons = 0;
    for (const Token& token : tokens) {
      colons = token.text == ":" ? std::max(colons, 0) + 1 : -std::max(colons, 0); // negative at the token after them
      if (token.text == "[") {
        ++attribute;
      } else if (token.text == "]") {
        --attribute;
      } else if (attribute > 0) {
        read.kept |= token.text == "no_destroy";
      } else if (token.text == "*" || token.text == "&" || others.contains(token.text)) {
        return {};
      } else if (
        (std::isalpha(static_cast<unsigned char>(token.text[0])) != 0 || token.text[0] == '_') &&
        !words.contains(token.text)
      ) {
        std::string name = token.text;
        if (colons == -2 && !read.types.empty()) { // only the last name of a::b::C is the type
          if (
            read.types.back() == "std" &&
            (name == "thread" || name == "jthread" || name == "future" || name == "shared_future")
          ) {
            // Not fa::thread, which detaches its thread and waits for none. The future of std::async waits as well.
            name = "std::thread";
          }
          read.types.pop_back();
        }
        read.types.push_back(name);
        read.line = token.line;
      }
    }
    if (read.types.size() < 2) {
      return {};
    }
    read.name = read.types.back();
    read.types.pop_back();
    return read;
  }

  void ReadCode(
    Code& code,
    const std::string& file,
    const std::string& text
  )
  {
    for (const auto& [line, words] : Lines(text)) {
      if (words.starts_with("#include")) {
        const std::size_t end = words.find_last_of("\">");
        const std::size_t begin = words.find_last_of("/\"<", end == 0 ? 0 : end - 1);
        code.includes[file].insert(words.substr(begin + 1, end - begin - 1));
      }
    }
    enum class Kind
    {
      Namespace,
      Class,
      Other,
      Value ///< the braces of `Type name{...}`: the statement goes on after them
    };
    struct Scope
    {
      Kind kind = Kind::Namespace;
      Class* members = nullptr;
      std::string name;      ///< of the class
      bool isStatic = false; ///< the object behind the class, `static struct {...} object;`
    };
    std::vector<Scope> scopes{{}};
    std::vector<Token> statement;
    int round = 0;       // open parentheses
    bool called = false; // the statement has had one
    bool set = false;    // it has had its `=`
    bool done = false;   // its declaration is read
    const auto read = [&] {
      const Scope& scope = scopes.back();
      const bool isStatic = std::ranges::any_of(statement, [](const Token& token) {
        return token.text == "static";
      });
      if (done || statement.empty() || (scope.kind != Kind::Class && scope.kind != Kind::Namespace && !isStatic)) {
        return;
      }
      done = true;
      // `Type name(...)` is a function, but with `static` in a function's body it is an object.
      if (called && scope.kind != Kind::Other) {
        return;
      }
      if (Declaration declaration = ReadDeclaration(statement); !declaration.types.empty()) {
        if (scope.kind == Kind::Class && !isStatic) {
          scope.members->members.push_back(declaration);
        } else {
          code.statics[file].push_back(declaration);
        }
      }
    };
    const auto next = [&] {
      statement.clear();
      called = set = done = false;
    };
    for (const Token& token : Tokens(text)) {
      if (token.text == "(") {
        called |= !set;
        read();
        ++round;
      } else if (token.text == ")") {
        round = std::max(0, round - 1);
      } else if (token.text == "{") {
        Scope inner{Kind::Other, nullptr, ""};
        const auto has = [&](const std::string_view word) {
          return std::ranges::find(statement, word, &Token::text);
        };
        const auto kind = std::ranges::find_if(statement, [](const Token& one) {
          return one.text == "class" || one.text == "struct";
        });
        if (
          round == 0 && !called && !set && (has("namespace") != statement.end() || has("extern") != statement.end())
        ) {
          inner.kind = Kind::Namespace;
        } else if (round == 0 && !called && !set && kind != statement.end() && has("enum") == statement.end()) {
          std::string name;
          std::string outer;
          for (auto word = kind + 1; word != statement.end(); ++word) {
            const bool isOf = word->text == ":" && word + 1 != statement.end() && (word + 1)->text == ":";
            if (isOf) {
              outer = std::exchange(name, "") + "::";
              ++word;
            } else if (word->text == ":" || word->text == "final") {
              break;
            } else if (std::isalpha(static_cast<unsigned char>(word->text[0])) != 0) {
              name = word->text;
            }
          }
          if (name.empty()) {
            name = "class in line " + std::to_string(token.line);
          }
          inner = {Kind::Class, &code.classes.emplace(outer + name, Class{file, {}})->second, name};
          inner.isStatic = has("static") != statement.end();
        } else if (round > 0 || set || (!called && !statement.empty() && scopes.back().kind != Kind::Other)) {
          read();
          inner.kind = Kind::Value;
        } else if (!called && std::ranges::find(statement, "static", &Token::text) != statement.end()) {
          read();
          inner.kind = Kind::Value;
        }
        scopes.push_back(inner);
        if (inner.kind != Kind::Value) {
          next();
          round = 0;
        }
      } else if (token.text == "}") {
        const Kind kind = scopes.back().kind;
        const std::string name = scopes.back().name;
        const bool isStatic = scopes.back().isStatic;
        if (scopes.size() > 1) {
          scopes.pop_back();
        }
        if (kind != Kind::Value) {
          next();
        }
        if (kind == Kind::Class) {
          if (isStatic) {
            statement.push_back({"static", token.line});
          }
          statement.push_back({name, token.line}); // `struct Name {...} object;`
        }
      } else if (token.text == ";" && round == 0 && scopes.back().kind != Kind::Value) {
        read();
        next();
      } else if (round == 0 && scopes.back().kind != Kind::Value) {
        if (token.text == "=") {
          read();
          set = true;
        } else if (!set && !called) {
          statement.push_back(token);
          const bool label = statement.size() == 2 && token.text == ":" &&
            (statement[0].text == "public" || statement[0].text == "private" || statement[0].text == "protected");
          if (label) {
            next();
          }
        }
      }
    }
  }

  /** The class that `type` means in `file`, inside the class `outer`, or null. */
  const Class* Find(
    const Code& code,
    const std::string& type,
    const std::string& file,
    const std::string& outer
  )
  {
    if (const auto inner = code.classes.find(outer + "::" + type); !outer.empty() && inner != code.classes.end()) {
      return &inner->second;
    }
    const auto [begin, end] = code.classes.equal_range(type);
    const Class* included = nullptr;
    int count = 0;
    for (auto one = begin; one != end; ++one) {
      if (one->second.file == file) {
        return &one->second;
      }
      const auto headers = code.includes.find(file);
      const std::string name = one->second.file.substr(one->second.file.find_last_of('/') + 1);
      if (headers != code.includes.end() && headers->second.contains(name)) {
        included = &one->second;
      }
      ++count;
    }
    return included != nullptr ? included : (count == 1 ? &begin->second : nullptr);
  }

  /** The names and signs of the code with one space between them, whatever its layout is. */
  std::string OneLine(
    const std::string& text
  )
  {
    std::string line = " ";
    for (const Token& token : Tokens(text)) {
      line += token.text + ' ';
    }
    return line;
  }

  /** Whether the comment above `line` says why the object may be destroyed. What it says wrongly goes to `wrong`. */
  bool Explained(
    const Texts& texts,
    const std::string& file,
    const int line,
    std::string& wrong
  )
  {
    const auto lines = Lines(texts.at(file));
    std::string comment;
    for (int above = line - 1; above > 0; --above) {
      const std::string& text = lines[static_cast<std::size_t>(above) - 1].second;
      const std::size_t begin = text.find_first_not_of(' ');
      if (begin == std::string::npos || text.compare(begin, 2, "//") != 0) {
        break;
      }
      comment = text.substr(begin + 2) + comment;
    }
    static const std::regex issue(R"(https://github\.com/Draiget/scfa-re/issues/\d+)");
    static const std::regex stop(R"(Stopped before the end by `(\w+)`)");
    if (std::regex_search(comment, issue)) {
      return true;
    }
    std::smatch named;
    static const std::regex given(R"(On Windows its threads build no static object: `([^`]+)`, `([^`]+)`)");
    if (std::regex_search(comment, named, given)) {
      const std::string code = OneLine(texts.at(file));
      for (const std::size_t part : {1U, 2U}) {
        const std::string snippet = OneLine(named[part]);
        if (snippet == " " || !code.contains(snippet)) { // Tokens passes over the text of strings
          wrong =
            ". The file has no `" + named[part].str() + "` any more, by which its threads are given what they need";
          return false;
        }
      }
      return true;
    }
    if (!std::regex_search(comment, named, stop)) {
      return false;
    }
    const std::string call = named[1].str() + '(';
    bool called = false;
    for (const auto& [other, text] : texts) {
      if (text.contains("atexit(" + named[1].str()) || text.contains("atexit(&" + named[1].str())) {
        wrong = ". " + named[1].str() + " is given to atexit in " + other + ", which is the same fault";
        return false;
      }
      for (std::size_t at = text.find(call); at != std::string::npos && !called; at = text.find(call, at + 1)) {
        // A call has no type before it, and stands on one line.
        const std::size_t before = at == 0 ? at : text.find_last_not_of(' ', at - 1);
        const bool typed = at > 0 && before != std::string::npos && before + 1 < at &&
          (std::isalnum(static_cast<unsigned char>(text[before])) != 0 || text[before] == '_');
        const std::size_t end = text.find(';', at);
        const std::size_t line = text.find('\n', at);
        called =
          !typed && end != std::string::npos && text[end - 1] == ')' && (line == std::string::npos || end < line);
      }
    }
    wrong = called ? "" : ". Nobody calls " + named[1].str() + "()";
    return called;
  }

  /** Every static object in src that owns a thread and is destroyed. */
  Breaches ThreadsJoinedAtTheEnd(
    const Texts& texts
  )
  {
    Code code;
    for (const auto& [file, text] : texts) {
      if (file.starts_with("src/")) {
        ReadCode(code, file, text);
      }
    }
    std::set<const Class*> owners;
    const auto owns = [&](const Declaration& declaration, const std::string& file, const std::string& outer) {
      return std::ranges::any_of(declaration.types, [&](const std::string& type) {
        return type == "std::thread" || (type != "thread" && owners.contains(Find(code, type, file, outer)));
      });
    };
    for (std::size_t before = 1; before != owners.size();) {
      before = owners.size();
      for (const auto& [name, one] : code.classes) {
        if (!owners.contains(&one) && std::ranges::any_of(one.members, [&](const Declaration& member) {
          return owns(member, one.file, name);
        })) {
          owners.insert(&one);
        }
      }
      if (owners.empty()) {
        break;
      }
    }
    Breaches breaches;
    for (const auto& [file, statics] : code.statics) {
      for (const Declaration& object : statics) {
        std::string wrong;
        if (!object.kept && owns(object, file, "") && !Explained(texts, file, object.line, wrong)) {
          breaches.push_back(
            {file,
             object.line,
             object.name + " owns a thread and is destroyed at the end of the program" + wrong,
             "on Windows the program can stand for ever then, after all its work: exit() holds the lock that the "
             "thread needs",
             "Write [[clang::no_destroy]] before it. If its destructor has work to do, stop it before the end and say "
             "above it "
             "`Stopped before the end by ...` with the name of the function"}
          );
        }
      }
    }
    return breaches;
  }

  const Texts& Engine()
  {
    static const Texts texts = [] {
      Texts all;
      Read(all, "src", std::regex(R"(.*\.(cpp|h|inl))"));
      return all;
    }();
    return texts;
  }

  TEST(
    ThreadRules,
    NoStaticObjectWaitsForItsThreadAtTheEnd
  )
  {
    const Breaches breaches = ThreadsJoinedAtTheEnd(Engine());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    ThreadRules,
    NoStaticObjectWaitsForItsThreadAtTheEnd_FindsEachMistake
  )
  {
    Texts planted = Engine(); // the real sources are read, not only the texts below
    planted["src/moho/sim/SimWorkerPool.cpp"] += "\nstatic std::thread sPlanted;\n";
    ExpectFound(ThreadsJoinedAtTheEnd, planted, "src/moho/sim/SimWorkerPool.cpp", "sPlanted owns a thread");

    const auto finds = [](const std::string& text, const int line, const std::string& name) {
      const Texts texts = {
        {"src/a/One.cpp", text},
        {"src/a/Pool.h", R"(
class Pool
{
public:
  ~Pool();
  int Count() const { return 1'000; }

private:
  struct Impl;
  std::unique_ptr<Impl> mImpl;
};
)"},
        {"src/a/Pool.cpp", "#include \"Pool.h\"\nstruct Pool::Impl\n{\n  std::vector<std::thread> threads;\n};\n"}
      };
      ExpectFound(ThreadsJoinedAtTheEnd, texts, "src/a/One.cpp", name + " owns a thread");
      const Breaches breaches = ThreadsJoinedAtTheEnd(texts);
      ASSERT_EQ(breaches.size(), 1U) << text << Tell(breaches);
      EXPECT_EQ(breaches[0].line, line) << text;
    };
    finds("std::thread gOne;\n", 1, "gOne");
    finds("namespace a\n{\n  std::jthread gOne;\n}\n", 3, "gOne");
    finds("#include \"a/Pool.h\"\nPool& Get()\n{\n  static Pool sPool;\n  return sPool;\n}\n", 4, "sPool");
    finds("Pool& Get()\n{\n  static Pool sPool(true);\n  return sPool;\n}\n", 3, "sPool");
    finds("Pool& Get()\n{\n  static Pool sPool{true};\n  return sPool;\n}\n", 3, "sPool");
    finds("std::unique_ptr<a::Pool> gPool = nullptr;\n", 1, "gPool");
    finds("struct Task\n{\n  int number = 0;\n  std::thread thread{};\n};\nTask gTask;\n", 6, "gTask");
    finds("struct Task\n{\n  std::thread thread;\n} gTask;\n", 4, "gTask");
    finds("struct\n{\n  std::vector<std::thread> threads;\n} gTasks;\n", 4, "gTasks");
    finds("std::future<void> gClosing;\n", 1, "gClosing");
    finds("static std::shared_future<void> sClosing;\n", 1, "sClosing");
    finds("void Go()\n{\n  static struct\n  {\n    std::jthread thread;\n  } sTask;\n}\n", 6, "sTask");
    finds("struct Task { std::optional<Pool> pool; };\nstatic std::map<int, Task> sTasks;\n", 2, "sTasks");
    finds("// Stopped before the end by `Stop`.\nstd::thread gOne;\nvoid Stop();\n", 2, "gOne");
    finds("// Stopped before the end by `Stop`.\nstd::thread gOne;\nint x = (Stop(), std::atexit(Stop));\n", 2, "gOne");
    finds("// Stopped before the end.\nstd::thread gOne;\n", 2, "gOne");
    const std::string given = "// On Windows its threads build no static object: `PlacementFor(role)`, "
                              "`Place(placement);`.\nstd::thread gOne;\n";
    finds(given + "void Start() { auto placement = PlacementFor(role); }\n// Place(placement);\n", 2, "gOne");
    finds(given + "void Main() { Place(placement); }\n", 2, "gOne");
    finds("// On Windows its threads build no static object.\nstd::thread gOne;\n", 2, "gOne");
    finds("// On Windows its threads build no static object: `\"a\"`, `\"b\"`.\nstd::thread gOne;\n", 2, "gOne");

    const auto passes = [](const std::string& text) {
      const Breaches breaches = ThreadsJoinedAtTheEnd({{"src/a/One.cpp", text}});
      EXPECT_TRUE(breaches.empty()) << text << Tell(breaches);
    };
    passes("[[clang::no_destroy]] std::thread gOne;\n");
    passes("void Run()\n{\n  [[clang::no_destroy]] static std::thread sOne;\n  std::thread two;\n}\n");
    passes("// Stopped before the end by `Stop`.\nstd::thread gOne;\nvoid End()\n{\n  Stop();\n}\n");
    passes("// It has work to do: https://github.com/Draiget/scfa-re/issues/1\nstd::thread gOne;\n");
    passes("struct Loader\n{\n  std::unique_ptr<fa::thread> thread;\n};\nLoader gLoader;\n");
    passes(given + "void Main() { Place(placement); }\nauto placement = PlacementFor( role );\n");
    passes("std::thread* gOne = nullptr;\nstd::thread Make(int number);\nvoid Take(std::thread one);\n");
    passes("// std::thread gOne;\nconst char* const gText = \"std::thread gOne;\";\n");
    passes("std::atomic<std::thread::id> gMain;\n");
    passes(
      "struct Task\n{\n  struct State\n  {\n    int step;\n  };\n  std::thread thread;\n};\nTask::State gState;\n"
    );
    passes("struct Task\n{\n  std::thread thread;\n};\nvoid Run()\n{\n  Task task;\n}\n");
  }
} // namespace
