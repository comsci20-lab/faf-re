// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

/* Compiles a source through ccache, so that an object in the cache is always of the files and the command that name it,
 * and a cache that cannot be used stops no build. Built by the configure (ScfaCompilerCache.cmake) and used on Windows,
 * where ccache refuses the options behind /clang: (https://github.com/Draiget/scfa-re/issues/905).
 *
 * ccache names an object after what the preprocessor prints, and then the compiler reads the files again. A file that
 * is saved in between would leave the object of its new text under the name of the old one, for every checkout.
 *
 * GUARDED(sim-parity): an object is kept only when the compiler read the very files whose digest names it.
 *   Why: in the simulation an object of other code is a desync. A second digest alone is not enough: a file that was
 *     changed for a moment (`git stash`, `git stash pop`) has its old text again when it is read the second time. So
 * the state of each file is compared too, and the compiler must have found the same files. Evidence:
 * https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#a-file-that-is-saved-during-a-compile
 * Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/CompileProgramTests.cpp To change it: every case
 * of tests/launch/compile-cases.txt must end as it says, here and in ScfaCompile.sh.
 *
 * The launcher of the compilers:
 *   scfa-compile <checkout> <checkout seen from the build folder> <ccache> <folder>[|<folder>...]
 *     <setting>=<value>... <compiler> <option>...
 * The folders are those in which clang looks for its configuration files.
 * ccache starts it in the place of the preprocessor and of the compiler:
 *   scfa-compile --read <compiler> <option>...
 *   scfa-compile --compile <compiler> <option>...
 */

#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace scfa::compile
{
  using Words = std::vector<std::string>;
  using Take = std::function<void(std::string_view)>;

  /** Which file a name leads to, and what tells that it was written since: its times are the system's, down to the
   * change of anything about it, which no program sets back. All zero: there is none. */
  struct FileState
  {
    std::pair<std::uint64_t, std::array<std::uint64_t, 2>> file{};
    std::array<std::int64_t, 5> written{};

    bool operator==(const FileState&) const = default;
  };

  /** What the rules need of the system: ScfaCompile.cpp has the real one, the tests one in memory. */
  class System
  {
  public:
    System() = default;
    System(const System&) = delete;
    System& operator=(const System&) = delete;
    virtual ~System() = default;

    /** Whether the compiler is clang-cl and paths are those of Windows. */
    [[nodiscard]] virtual bool IsWindows() const = 0;
    virtual FileState StateOf(const std::string& path) = 0;
    /** The same of a folder: its times move when it is renamed, and when a file in it comes or goes. */
    virtual FileState FolderStateOf(const std::string& path) = 0;
    /** A variable of the environment, "" when there is none. */
    virtual std::string Variable(const std::string& name) = 0;
    virtual void SetVariable(const std::string& name, const std::string& value) = 0;
    /** The bytes of a file, "" when there is none. */
    virtual std::string Load(const std::string& path) = 0;
    /** The files *.cfg in <folder>, by whole paths and in their order. */
    virtual Words ConfigurationsIn(const std::string& folder) = 0;
    /** Waits until no other process has <path> and keeps it until this one ends. */
    virtual bool Lock(const std::string& path) = 0;
    virtual bool Save(const std::string& path, const std::string& bytes) = 0;
    virtual bool Print(bool errors, const std::string& text) = 0;
    /** The digest of all that <feed> hands on, or "". */
    virtual std::string DigestOf(const std::function<void(const Take&)>& feed) = 0;
    /** Runs a program and hands on what it prints, with its messages when <messages>, or else without. Each of these
     * returns the status of the program, which is not 0 when it did not start. */
    virtual int Run(const Words& command, bool messages, const Take& take) = 0;
    /** Runs a program that prints for itself. */
    virtual int Run(const Words& command) = 0;
    /** This program, by its whole path. */
    virtual std::string OwnPath() = 0;
  };

  // ---- The text ----

  /** What one reading of the files gave. */
  struct Text
  {
    int status = 1;
    std::string digest;
    std::set<std::string> files;
  };

  inline bool IsWord(
    char letter
  )
  {
    return (letter >= '0' && letter <= '9') || (letter >= 'A' && letter <= 'Z') || (letter >= 'a' && letter <= 'z') ||
      letter == '_';
  }

  /** Whether <line> has what the text does not show: a file that the compiler reads for #embed, or for .incbin and
   * .include of the assembler, or the time of the compile. A source with such a line is compiled every time. */
  inline bool HidesSomething(
    std::string_view line
  )
  {
    const std::size_t hash = line.find_first_not_of(" \t");
    if (hash != std::string_view::npos && line[hash] == '#') {
      if (line.contains("embed")) { // a comment may stand between the two
        return true;
      }
    }
    for (const std::string_view name : {"__DATE__", "__TIME__", "__TIMESTAMP__"}) {
      if (line.contains(name)) {
        return true;
      }
    }
    for (std::size_t at = line.find(".inc"); at != std::string_view::npos; at = line.find(".inc", at + 1)) {
      const std::string_view rest = line.substr(at + 4);
      const std::size_t length = rest.starts_with("bin") ? 3 : rest.starts_with("lude") ? 4 : 0;
      if (length != 0 && (rest.size() == length || !IsWord(rest[length]))) {
        return true;
      }
    }
    return false;
  }

  /** <text> with the literals that stand beside each other joined, as the compiler joins them: ".in" "cbin" is a word
   * that HidesSomething has to find. */
  inline std::string JoinLiterals(
    std::string_view text
  )
  {
    std::string joined;
    joined.reserve(text.size());
    for (std::size_t at = 0; at < text.size(); ++at) {
      if (text[at] == '"') {
        const std::size_t next = text.find_first_not_of(" \t\r\f\v", at + 1);
        if (next != std::string_view::npos && text[next] == '"') {
          at = next;
          continue;
        }
      }
      joined += text[at];
    }
    return joined;
  }

  /** Whether a line of a text hides something, also in literals that go on in the next line. */
  class LineReader
  {
  public:
    [[nodiscard]] bool Hides(
      std::string_view line
    )
    {
      if (line.starts_with('#')) {
        return HidesSomething(line); // a line between two literals does not part them
      }
      if (mOpen.empty() && !line.contains('"')) {
        return HidesSomething(line);
      }
      const std::string whole = JoinLiterals(mOpen + std::string(line));
      const std::size_t last = whole.find_last_not_of(" \t\r\f\v");
      const std::size_t length = std::string_view(".include\"").size();
      mOpen.clear();
      if (last != std::string::npos && whole[last] == '"') {
        mOpen = whole.substr(last + 1 > length ? last + 1 - length : 0, length);
      }
      return HidesSomething(whole);
    }

  private:
    std::string mOpen; ///< the end of the lines before, when a literal ended there
  };

  /** The file that a line like `# 12 "a.h" 1` or `#line 12 "a.h"` names, or "". */
  inline std::string NamedFile(
    std::string_view line
  )
  {
    if (!line.starts_with("# ") && !line.starts_with("#line ")) {
      return "";
    }
    const std::size_t number = line.find(' ') + 1;
    const std::size_t end = line.find_first_not_of("0123456789", number);
    if (end == number || end == std::string_view::npos || !line.substr(end).starts_with(" \"")) {
      return "";
    }
    std::string file;
    for (std::size_t at = end + 2; at < line.size() && line[at] != '"'; ++at) {
      at += line[at] == '\\' && at + 1 < line.size() ? 1 : 0;
      file += line[at];
    }
    return file.starts_with('<') ? "" : file; // <built-in>
  }

  inline bool IsDigest(
    const std::string& text
  )
  {
    return text.size() >= 32 && text.find_first_not_of("0123456789abcdef") == std::string::npos;
  }

  /** What the text does not say of a file of <bytes>: clang gives every line the end of the main file's lines, and the
   * object holds a digest of the file as it is on the drive. Almost always one letter, else all of it. */
  inline std::string LineEnds(
    const std::string& bytes
  )
  {
    std::string ends = bytes.starts_with("\xEF\xBB\xBF") ? "b" : "";
    ends += bytes.ends_with('\n') ? "" : "e";
    const auto returns = std::ranges::count(bytes, '\r');
    if (returns == 0) {
      return ends + 'n';
    }
    std::ptrdiff_t both = 0;
    for (std::size_t at = bytes.find("\r\n"); at != std::string::npos; at = bytes.find("\r\n", at + 2)) {
      ++both;
    }
    return both == returns && both == std::ranges::count(bytes, '\n') ? ends + 'r' : bytes;
  }

  /** A digest of the configuration files of clang, which add options that no command shows; "" without one. Nothing
   * when one leads to another file, whose bytes nobody would count (https://github.com/Draiget/scfa-re/issues/1030). */
  inline std::optional<std::string> Configured(
    System& system
  )
  {
    std::string all;
    const std::string folders = system.Variable("SCFA_COMPILE_FOLDERS") + '|';
    for (std::size_t from = 0, end = 0; (end = folders.find('|', from)) != std::string::npos; from = end + 1) {
      if (end == from) {
        continue;
      }
      for (const std::string& file : system.ConfigurationsIn(folders.substr(from, end - from))) {
        const std::string bytes = system.Load(file);
        for (const std::string_view word : {"@", "profile", "coverage", "plugin", "list=", "native"}) {
          if (bytes.contains(word)) {
            return {};
          }
        }
        all += file + '\0' + bytes + '\0';
      }
    }
    if (all.empty()) {
      return "";
    }
    const std::string digest = system.DigestOf([&](const Take& count) {
      count(all);
    });
    return IsDigest(digest) ? std::optional(digest) : std::nullopt;
  }

  /** Runs <command>, which prints the text of a source with all that it includes. The digest is of the text, of the
   * ends of the lines in its files, of the configuration files, of every word of <command> and of every word of
   * <given>, the command of the build: ccache leaves out the definitions, as it expects them to show in the text, and
   * here they do not; it gives some options to the compiler alone; and what stands behind --ccache-skip has to count as
   * well. */
  inline Text ReadText(
    System& system,
    const Words& given,
    const Words& command
  )
  {
    Text text;
    bool hides = false;
    LineReader reader;
    const auto look = [&](std::string_view line) {
      hides = reader.Hides(line) || hides;
      if (std::string file = NamedFile(line); !file.empty()) {
        text.files.insert(std::move(file));
      }
    };
    text.digest = system.DigestOf([&](const Take& count) {
      for (const Words* const words : {&given, &command}) {
        for (const std::string& word : *words) {
          count(word + '\0');
        }
        count(std::string_view("\0", 1)); // where the one ends and the other begins
      }
      count(system.Variable("SCFA_COMPILE_CONFIGURED") + '\0');
      std::string begun; // a line that the next piece ends
      text.status = system.Run(command, false, [&](std::string_view piece) {
        count(piece);
        std::size_t from = 0;
        for (std::size_t end = piece.find('\n'); end != std::string_view::npos; end = piece.find('\n', from)) {
          begun.append(piece.substr(from, end - from));
          look(begun);
          begun.clear();
          from = end + 1;
        }
        begun.append(piece.substr(from));
      });
      look(begun);
      for (const std::string& file : text.files) {
        count(LineEnds(system.Load(file)));
      }
    });
    if (text.status == 0 && (hides || !IsDigest(text.digest))) {
      text.status = 1;
    }
    return text;
  }

  // ---- In the place of the preprocessor and of the compiler ----

  /** What one of the three steps of a compile leaves for the next, in the file <object>.text. */
  struct Note
  {
    std::string digest; ///< "" until the files were read
    Words given;        ///< the command of the build
    Words reading;      ///< the command that read the files
    Words files;        ///< those that the text names
    Words list;         ///< those that clang listed for it: also what __has_include found, which the text does not name
  };

  inline bool Save(
    System& system,
    const Note& note
  )
  {
    std::string bytes = note.digest + '\0';
    for (const Words* const words : {&note.given, &note.reading, &note.files, &note.list}) {
      bytes += std::to_string(words->size()) + '\0';
      for (const std::string& word : *words) {
        bytes += word + '\0';
      }
    }
    return system.Save(system.Variable("SCFA_COMPILE_TEXT"), bytes);
  }

  /** Nothing when the file is not whole. */
  inline std::optional<Note> LoadNote(
    System& system
  )
  {
    const std::string bytes = system.Load(system.Variable("SCFA_COMPILE_TEXT"));
    std::size_t from = 0;
    const auto next = [&]() -> std::optional<std::string> {
      const std::size_t end = bytes.find('\0', from);
      if (end == std::string::npos) {
        return {};
      }
      const std::size_t begin = std::exchange(from, end + 1);
      return bytes.substr(begin, end - begin);
    };
    Note note;
    const std::optional<std::string> digest = next();
    if (!digest) {
      return {};
    }
    note.digest = *digest;
    for (Words* const words : {&note.given, &note.reading, &note.files, &note.list}) {
      const std::optional<std::string> count = next();
      for (std::size_t left = count ? std::strtoul(count->c_str(), nullptr, 10) : 0; left > 0; --left) {
        const std::optional<std::string> word = next();
        if (!word) {
          return {};
        }
        words->push_back(*word);
      }
      if (!count) {
        return {};
      }
    }
    return note;
  }

  /** The file that <command> has the compiler write its list of all files to: "" when it asks for none, and nothing
   * when it asks in another way than CMake does, so that nobody here knows for certain which list there will be. */
  inline std::optional<std::string> ListOf(
    const Words& command,
    bool windows
  )
  {
    // CMake writes these words for clang-cl since 4.3. An older one has it show the files (/showIncludes).
    const std::string_view own = windows ? "clang:-" : "";
    std::optional<std::string> file;
    bool all = false;
    bool other = false;
    for (std::size_t at = 0; at < command.size(); ++at) {
      const std::string& word = command[at];
      if (!(word.starts_with('-') || (windows && word.starts_with('/'))) || !word.substr(1).starts_with(own)) {
        continue;
      }
      const std::string option = word.substr(1 + own.size());
      if (option == "MD") {
        all = true;
      } else if (option.starts_with("MF") && !file) {
        file = windows ? option.substr(2) : option == "MF" && at + 1 < command.size() ? command[at + 1] : "";
      } else if (option.starts_with("MF") || option == "MMD" || option == "MM" || option == "M") {
        other = true;
      }
    }
    if (!file && !all && !other) {
      return "";
    }
    const bool certain = file && !file->empty() && *file != "-" && all && !other; // "-" is the standard output
    return certain ? file : std::nullopt;
  }

  /** <command> with a list of its files, also when the build has them shown: that leaves out what __has_include found.
   */
  inline Words WithList(
    System& system,
    Words command
  )
  {
    if (ListOf(command, system.IsWindows()) == "") {
      const std::string list = system.Variable("SCFA_COMPILE_TEXT") + ".list";
      const Words option = system.IsWindows() ? Words{"/clang:-MD", "/clang:-MF" + list} : Words{"-MD", "-MF", list};
      command.insert(command.begin() + 1, option.begin(), option.end());
    }
    return command;
  }

  /** Takes an earlier list away, so that the one that is there after <command> is its own. */
  inline bool EmptyList(
    System& system,
    const Words& command
  )
  {
    const std::optional<std::string> list = ListOf(command, system.IsWindows());
    return list && system.Save(*list, "");
  }

  /** <path> as clang writes it into a list. In the text it has the strokes of the options and of the source. */
  inline std::string AsListed(
    const System& system,
    std::string path
  )
  {
    if (system.IsWindows()) {
      std::ranges::replace(path, '/', '\\');
    }
    return path;
  }

  /** The files in the list that <command> made the compiler write for <source>, each once. Nothing when there is no
   * list or not the whole one: Ninja would build with what is left of it. */
  inline std::optional<std::set<std::string>> Listed(
    System& system,
    const Words& command,
    const std::string& source
  )
  {
    std::string all = system.Load(ListOf(command, system.IsWindows()).value_or(""));
    std::erase(all, '\r'); // clang-cl ends the lines of its list as Windows does
    const std::size_t colon = all.find(": ");
    if (colon == std::string::npos || !all.ends_with('\n') || all.ends_with("\\\n")) {
      return {};
    }
    std::set<std::string> files;
    std::string file;
    for (std::size_t at = colon + 1; at <= all.size(); ++at) {
      const char letter = at < all.size() ? all[at] : '\n';
      const char next = at + 1 < all.size() ? all[at + 1] : '\n';
      if ((letter == '\\' && (next == ' ' || next == '#')) || (letter == '$' && next == '$')) {
        file += next;
        ++at;
      } else if (letter == ' ' || letter == '\n' || (letter == '\\' && next == '\n')) {
        if (!file.empty()) {
          files.insert(std::exchange(file, ""));
        }
      } else {
        file += letter;
      }
    }
    if (!files.contains(AsListed(system, source))) {
      return {};
    }
    return files;
  }

  /** Takes the lines of /showIncludes out of <messages>. */
  inline std::string TakeShown(
    std::string& messages
  )
  {
    std::string shown;
    std::string others;
    for (std::size_t from = 0; from < messages.size();) {
      const std::size_t end = std::min(messages.find('\n', from), messages.size() - 1) + 1;
      const std::string line = messages.substr(from, end - from);
      from = end;
      (line.starts_with("Note: including file:") ? shown : others) += line;
    }
    messages = others;
    return shown;
  }

  /** Prints the digest in the place of the text, which so reaches no file: ccache writes what this prints into its
   * cache and reads it there, also when it then finds the object, and the text of an average source has 15 MB. */
  inline int Read(
    System& system,
    Words command
  )
  {
    // The text keeps every comment and line, and the names of all files. clang-cl has this option for clang alone.
    command.insert(command.begin() + 1, system.IsWindows() ? "/clang:-frewrite-includes" : "-frewrite-includes");
    std::optional<Note> note = LoadNote(system);
    if (!note) {
      return 1;
    }
    command = WithList(system, std::move(command));
    if (!EmptyList(system, command)) {
      return 1;
    }
    const Text text = ReadText(system, note->given, command);
    // With another status than 0 ccache keeps nothing. So it never gets half a digest or none: that would be the same
    // one for many sources.
    if (text.status != 0) {
      return text.status;
    }
    const std::optional<std::set<std::string>> list = Listed(system, command, note->given.back());
    if (!list) {
      return 1;
    }
    note->digest = text.digest;
    note->reading = std::move(command);
    std::set<std::string> files;
    std::ranges::transform(text.files, std::inserter(files, files.end()), [&](const std::string& file) {
      return AsListed(system, file);
    });
    note->files.assign(files.begin(), files.end());
    note->list.assign(list->begin(), list->end());
    return Save(system, *note) && system.Print(false, text.digest + "\n") ? 0 : 1;
  }

  /** The folders on the way from the checkout or the build folder to <names>, each with its state. A name leads there
   * also by its whole path or in a roundabout way, so the two are known by their number and not by their name. Nothing
   * when a look fails: then nobody can say where a name leads. */
  inline std::optional<std::map<std::string, FileState>> FoldersOf(
    System& system,
    const Words& names
  )
  {
    const FileState build = system.FolderStateOf(".");
    const FileState checkout = system.FolderStateOf(system.Variable("SCFA_COMPILE_CHECKOUT"));
    if (build == FileState{} || checkout == FileState{}) {
      return {};
    }
    std::map<std::string, FileState> inside;
    std::set<std::string> outside; // folders of the system, which change at any time
    for (const std::string& name : names) {
      std::map<std::string, FileState> above;
      std::string folder = name;
      bool isInside = false;
      for (;;) {
        const std::size_t end = folder.find_last_of("/\\");
        if (end == std::string::npos) { // a name from the build folder on
          isInside = folder != "..";
          break;
        }
        folder.erase(end);
        const bool isRoot = folder.empty() || folder.ends_with(':') ||
          (end > 1 && folder.find_last_of("/\\") == 1 && folder[0] == folder[1]);
        if (isRoot || outside.contains(folder)) {
          break;
        }
        if (inside.contains(folder)) {
          isInside = true;
          break;
        }
        const FileState state = system.FolderStateOf(folder);
        if (state == FileState{}) {
          return {};
        }
        if (state.file == build.file || state.file == checkout.file) {
          isInside = true;
          break;
        }
        above.emplace(folder, state);
      }
      for (auto& [path, state] : above) {
        if (isInside) {
          inside.emplace(path, state);
        } else {
          outside.insert(path);
        }
      }
    }
    return inside;
  }

  inline int Compile(
    System& system,
    const Words& command
  )
  {
    const std::optional<Note> note = LoadNote(system);
    if (!note || note->digest.empty()) {
      return 1;
    }
    // The files that the text names and those that clang listed for it, which are nearly the same, and the folders on
    // the way to them: a folder that was swapped for another one and put back brings its files back as they were, and
    // only its own times have moved.
    const std::optional<std::map<std::string, FileState>> folders = FoldersOf(system, note->list);
    std::map<std::string, FileState> files;
    for (const Words* const names : {&note->files, &note->list}) {
      for (const std::string& name : *names) {
        if (!files.contains(name)) {
          files.emplace(name, system.StateOf(name));
        }
      }
    }
    // Some volumes have no number for a file. Without its state nobody can tell that it was another one for a moment.
    const bool withoutState = std::ranges::any_of(note->list, [&](const std::string& name) {
      return files.at(name) == FileState{};
    });
    if (!folders || withoutState) {
      return 1;
    }
    const auto areAsBefore = [&] {
      return std::ranges::all_of(
               files,
               [&](const auto& file) {
        return system.StateOf(file.first) == file.second;
      }
             ) &&
        std::ranges::all_of(*folders, [&](const auto& folder) {
        return system.FolderStateOf(folder.first) == folder.second;
      });
    };

    const Words withList = WithList(system, command);
    if (!EmptyList(system, withList)) {
      return 1;
    }
    std::string messages;
    const int status = system.Run(withList, true, [&](std::string_view piece) {
      messages += piece;
    });
    if (status != 0) {
      return status; // without a word: the compiler runs once more, past the cache, and says what is wrong
    }
    // It found the same files as the reading did: no other one, and none less. So does the last reading, whose list is
    // the one that Ninja gets.
    const auto isTheSame = [&](const Words& run) {
      const std::optional<std::set<std::string>> list = Listed(system, run, note->given.back());
      return list && std::ranges::equal(*list, note->list);
    };
    if (!isTheSame(withList) || !EmptyList(system, note->reading)) {
      return 1;
    }
    const Text again = ReadText(system, note->given, note->reading);
    if (
      again.status != 0 || again.digest != note->digest || !isTheSame(note->reading) || !areAsBefore() ||
      Configured(system) != system.Variable("SCFA_COMPILE_CONFIGURED")
    ) {
      return 1;
    }
    const std::string shown = TakeShown(messages);
    return system.Print(false, shown) && system.Print(true, messages) ? 0 : 1;
  }

  // ---- The launcher ----

  /** Whether <path> begins with <folder>. On Windows a name has no case, and either slash. */
  inline bool IsIn(
    std::string_view path,
    std::string_view folder,
    bool windows
  )
  {
    const auto plain = [&](char letter) {
      return !windows                    ? letter
        : letter == '/'                  ? '\\'
        : letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a')
                                         : letter;
    };
    return !folder.empty() && path.size() >= folder.size() &&
      std::ranges::equal(path.substr(0, folder.size()), folder, {}, plain, plain) &&
      (path.size() == folder.size() || plain(path[folder.size()]) == plain('/'));
  }

  /** The folder of the checkout as the build names it, and as the compiler is to see it. */
  struct Folders
  {
    std::string checkout;
    std::string checkoutFromBuild;
  };

  /** <word> with a path in the checkout given from the build folder on, where the compiler runs. clang-cl hashes the
   * path of a source into names, and a path of an option names the object; so both are the same in every checkout.
   * A file of the build folder is named through the checkout too: the linker, which writes whole paths for the
   * debugger, puts one folder before all of them. Only where the compiler opens the path: a definition has another
   * meaning then. */
  inline std::string Relative(
    const std::string& word,
    const Folders& folders,
    bool windows
  )
  {
    for (const std::string_view option :
         {"",
          "-I",
          "/I",
          "-imsvc",
          "/imsvc",
          "-isystem",
          "-external:I",
          "/external:I",
          "-FI",
          "/FI",
          "/clang:-idirafter",
          "-fprofile-use=",
          "-fprofile-remapping-file="}) {
      if (!word.starts_with(option)) {
        continue;
      }
      std::string path = word.substr(option.size());
      if (!IsIn(path, folders.checkout, windows)) {
        continue;
      }
      path.replace(0, folders.checkout.size(), folders.checkoutFromBuild);
      if (windows) {
        std::ranges::replace(path, '/', '\\');
      }
      return std::string(option) + path;
    }
    return word;
  }

  /** Whether <word> is the option <name> of clang-cl, which takes either sign before it. */
  inline bool IsClOption(
    std::string_view word,
    std::string_view name
  )
  {
    return (word.starts_with('-') || word.starts_with('/')) && word.substr(1).starts_with(name);
  }

  /** What ccache gets for <command>, or nothing when this is no compile for the cache. */
  inline std::optional<Words> ForTheCache(
    System& system,
    const Words& command
  )
  {
    const bool windows = system.IsWindows();
    // Variables that change an object and stand in no command.
    for (const char* const name :
         {"CCC_OVERRIDE_OPTIONS",
          "RC_DEBUG_OPTIONS",
          "RC_DEBUG_PREFIX_MAP",
          "CCACHE_DISABLE",
          "CL",
          "_CL_",
          "CLANG_NO_DEFAULT_CONFIG"}) {
      if (!system.Variable(name).empty()) {
        return {};
      }
    }
    Words words;
    bool object = false;
    bool compile = false;
    bool shows = false;
    const std::optional<std::string> list = ListOf(command, windows);
    for (const std::string& word : command) {
      if (word.starts_with('@')) { // ccache and the compiler may take such a file apart in two ways
        return {};
      }
      compile = compile || word == "-c" || word == "/c";
      object = object || word == "-o" || (windows && IsClOption(word, "Fo"));
      shows = shows || (windows && IsClOption(word, "showIncludes"));
      // The bytes of the first would not count, and with the second the processor of this computer would not.
      if (word.contains("-fprofile-remapping-file=") || word.ends_with("=native")) {
        return {};
      }
      // A configuration file by its name: only the folders of them are counted (Launch).
      if (word.contains("--config") && !word.contains("-dir=")) {
        return {};
      }
      // clang counts the regions of the coverage's report, and only the compiler itself knows its folder there.
      if (word.contains("-fcoverage-mapping")) {
        return {};
      }
      // A profile that somebody may write to: the one of ScfaPgoNames.cmake is never written again.
      for (const std::string_view option : {"-fprofile-use=", "-fprofile-instr-use="}) {
        if (const std::size_t at = word.find(option); at != std::string::npos) {
          // From the build folder on, as Relative gives it: a whole path is one outside the checkout.
          const std::string profile = (windows ? "\\" : "/") + word.substr(at + option.size());
          if (
            profile.contains(':') || profile.starts_with("//") ||
            !profile.contains(windows ? "\\pgo\\profile-" : "/pgo/profile-") || !profile.ends_with(".profdata")
          ) {
            return {};
          }
        }
      }
      // ccache does not read these, so it cannot know that one names a file whose bytes would count. A folder is no
      // such file: what is taken from it is in the text.
      if (windows && IsClOption(word, "clang:")) {
        const std::string value = word.substr(7);
        if (system.StateOf(value) != FileState{} || system.StateOf(value.substr(value.find('=') + 1)) != FileState{}) {
          return {};
        }
        words.emplace_back("--ccache-skip");
      } else if (word.starts_with("--config-")) { // ccache refuses it, and Configured reads what is in the folder
        words.emplace_back("--ccache-skip");
      }
      words.push_back(word);
    }
    return object && compile && (list == "" ? shows : list.has_value()) ? std::optional(words) : std::nullopt;
  }

  inline std::string ObjectOf(
    const Words& command,
    bool windows
  )
  {
    for (std::size_t at = 0; at < command.size(); ++at) {
      if (command[at] == "-o" && at + 1 < command.size()) {
        return command[at + 1];
      }
      if (windows && IsClOption(command[at], "Fo")) {
        return command[at].substr(3);
      }
    }
    return "";
  }

  inline int Launch(
    System& system,
    const Words& words
  )
  {
    const Folders folders{words[0], words[1]};
    const std::string& ccache = words[2];
    const auto compiler = std::ranges::find_if(words.begin() + 4, words.end(), [](const std::string& word) {
      return !word.contains('=');
    });
    if (compiler == words.end()) {
      system.Print(true, "scfa-compile: no compiler in the command\n");
      return 1;
    }
    Words command{*compiler};
    std::transform(compiler + 1, words.end(), std::back_inserter(command), [&](const std::string& word) {
      return Relative(word, folders, system.IsWindows());
    });
    std::string configurations = words[3];
    for (const std::string& word : command) {
      if (word.contains("--config-") && word.contains("-dir=")) {
        configurations += '|' + word.substr(word.find('=') + 1);
      }
    }
    system.SetVariable("SCFA_COMPILE_FOLDERS", configurations);
    system.SetVariable("SCFA_COMPILE_CCACHE", ccache);
    // Another build in this folder, as the one that an editor starts, may write to the same object at any moment, and
    // ccache reads what it keeps from the folder. So one waits for the other, also when it goes past the cache.
    const std::string object = ObjectOf(command, system.IsWindows());
    const bool alone = !object.empty() && system.Lock(object + ".lock");
    const std::optional<std::string> configured = Configured(system);
    if (const std::optional<Words> cached = ForTheCache(system, command); cached && alone && configured) {
      system.SetVariable("SCFA_COMPILE_TEXT", object + ".text");
      system.SetVariable("SCFA_COMPILE_CONFIGURED", *configured);
      system.SetVariable("SCFA_COMPILE_CHECKOUT", folders.checkoutFromBuild);
      // ccache cuts these commands at each space, so it looks for the program in `path`.
      const std::string own = system.OwnPath();
      const std::size_t name = own.find_last_of(system.IsWindows() ? "/\\" : "/") + 1;
      Words through{ccache};
      through.insert(through.end(), words.begin() + 4, compiler);
      through.push_back("prefix_command=" + own.substr(name) + " --compile");
      through.push_back("prefix_command_cpp=" + own.substr(name) + " --read");
      through.push_back("path=" + own.substr(0, name - 1));
      if (system.IsWindows()) { // how WordsOf reads the file of a long command
        through.push_back("response_file_format=windows");
      }
      through.insert(through.end(), cached->begin(), cached->end());
      // This also takes away the digest of an earlier compile.
      if (
        Save(system, Note{.digest = "", .given = command, .reading = {}, .files = {}, .list = {}}) &&
        system.Run(through) == 0
      ) {
        return 0;
      }
    }
    // The compiler itself has the last word, on a source with a mistake too: it reads the files as they are now.
    return system.Run(command);
  }

  /** The words of a command line as a program of Windows takes them:
   * https://learn.microsoft.com/cpp/c-language/parsing-c-command-line-arguments */
  inline Words WordsOf(
    std::string_view line
  )
  {
    Words words;
    std::string word;
    bool quoted = false;
    bool begun = false;
    for (std::size_t at = 0; at <= line.size(); ++at) {
      const char letter = at < line.size() ? line[at] : '\n';
      if (at == line.size() || (!quoted && std::string_view(" \t\r\n").contains(letter))) {
        if (begun) {
          words.push_back(std::exchange(word, ""));
        }
        begun = false;
        continue;
      }
      begun = true;
      if (letter == '\\') {
        const std::size_t end = std::min(line.find_first_not_of('\\', at), line.size());
        const bool quote = end < line.size() && line[end] == '"';
        word.append(quote ? (end - at) / 2 : end - at, '\\');
        const bool plain = quote && (end - at) % 2 == 1;
        word += plain ? "\"" : "";
        at = plain ? end : end - 1;
      } else if (letter == '"') {
        quoted = !quoted;
      } else {
        word += letter;
      }
    }
    return words;
  }

  inline int Main(
    System& system,
    Words words
  )
  {
    // On Windows ccache gives a command of more than 8,192 letters in a file:
    // https://github.com/ccache/ccache/blob/v4.14.4/src/ccache/execute.cpp#L182-L203
    if (system.IsWindows() && words.size() == 1 && words[0].starts_with('@')) {
      words = WordsOf(system.Load(words[0].substr(1)));
    }
    if (words.size() >= 2 && (words[0] == "--read" || words[0] == "--compile")) {
      const bool reads = words[0] == "--read";
      words.erase(words.begin());
      return reads ? Read(system, std::move(words)) : Compile(system, words);
    }
    if (words.size() < 5) {
      system.Print(
        true, "usage: scfa-compile <checkout> <checkout from the build folder> <ccache> <folders> <compiler> ...\n"
      );
      return 1;
    }
    return Launch(system, words);
  }
} // namespace scfa::compile
