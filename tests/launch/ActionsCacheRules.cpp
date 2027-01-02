// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * What keeps GitHub's cache for the entries that are read: it has 10 GB for the whole repository, and what was not read
 * for longest goes first, also when it is what each build needs.
 *
 * GUARDED(performance): one action saves, for the default branch alone, and one content has one name.
 *   Why: an entry of another branch is read by that branch only, and takes the place of one that all read. So does a
 *   second entry of one content.
 * GUARDED(parity): no built program is stored.
 *   Why: the replay check played with a stored `headless`, whose name left out a file that its sources are made from. A
 *   change of that file was checked with the program of before it.
 *   To change it: docs/development/COMMANDS.md, "GitHub's cache".
 * GUARDED(parity): two workflows take compiled code from the cache, for what nobody plays and nobody gets.
 *   Why: an object of other code in a release or in a replay check is a desync with every other player, or one that the
 *   check does not see. The compiler cache keeps such objects out by the text of a source; these builds do not rely on
 * it. To change it: the same page.
 */

#include "Rules.h"

#include <algorithm>
#include <filesystem>
#include <iterator>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace
{
  using rules::Breach;
  using rules::Breaches;
  using rules::Checkout;
  using rules::Command;
  using rules::ExpectFound;
  using rules::ExpectKept;
  using rules::kSource;
  using rules::Planted;
  using rules::Read;
  using rules::ReadCMake;
  using rules::Texts;

  constexpr const char* kSave = ".github/actions/save-cache/action.yml";
  constexpr const char* kAndroid = ".github/workflows/android-client.yml";
  constexpr const char* kFills = ".github/workflows/cache-downloads.yml";
  constexpr const char* kDeletes = ".github/workflows/cache-entries.yml";
  constexpr const char* kKinds = "cmake/settings/cache.cmake";
  constexpr const char* kTake = "$/.github/actions/compiled-code";
  constexpr const char* kKeep = "$/.github/actions/keep-compiled-code";
  constexpr const char* kWhy = "the cache of 10 GB fills with what nobody reads, and what each build reads goes first";

  /**
   * A step that reads or saves an entry: what it uses, its key and its paths, one behind the other.
   */
  struct Entry
  {
    std::string file;
    int line = 0;
    std::string uses;
    std::string key;
    std::string paths;
  };

  std::vector<Entry> Entries(
    const Texts& checkout
  )
  {
    static const std::regex value(R"re(^ +(?:- )?(uses|key|path): *["']?([^"'#]*[^"'# ])?)re");
    static const std::regex item(R"(^ +- [a-z-]+:)");
    std::vector<Entry> all;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/") || !file.ends_with(".yml") || file == kSave) {
        continue;
      }
      std::istringstream lines(text);
      Entry step{file};
      std::string::size_type paths_at = std::string::npos; // the column of `path: |`, while its lines go on
      int number = 0;
      const auto end = [&] {
        if (step.uses.contains("actions/cache") || step.uses.contains("actions/save-cache")) {
          all.push_back(step);
        }
        step = {file};
      };
      for (std::string line; std::getline(lines, line);) {
        ++number;
        const std::string::size_type column = line.find_first_not_of(' ');
        if (paths_at != std::string::npos && column != std::string::npos && column > paths_at) {
          step.paths += line.substr(column) + "\n";
          continue;
        }
        paths_at = std::string::npos;
        if (std::regex_search(line, item)) {
          end();
        }
        std::smatch found;
        if (!std::regex_search(line, found, value)) {
          continue;
        }
        if (found[1] == "uses") {
          step.uses = found[2];
          step.line = number;
        } else if (found[1] == "key") {
          // The expressions of a key hold quotes themselves.
          step.key = line.substr(line.find("key:") + 4);
          step.key.erase(0, step.key.find_first_not_of(" \""));
        } else if (found[2] == "|" || found[2] == ">" || found[2] == ">-") {
          paths_at = column;
        } else {
          step.paths = found[2].str() + "\n";
        }
      }
      end();
    }
    return all;
  }

  /**
   * A key with the last name of each value in place of where the value comes from, which differs between workflows.
   */
  std::string Formula(
    const std::string& key
  )
  {
    static const std::regex value(R"(\$\{\{ *(?:[A-Za-z0-9_-]+\.)+([A-Za-z0-9_-]+) *\}\})");
    static const std::regex llvm(R"(<LLVM_VERSION>)"); // what windows-build/action.yml and the nightly call it
    return std::regex_replace(std::regex_replace(key, value, "<$1>"), llvm, "<windows-llvm>");
  }

  Breaches PlacesThatSaveThemselves(
    const Texts& checkout
  )
  {
    static const std::regex saves(R"(^actions/cache(/save)?@)");
    static const std::regex off(R"(\n +cache: false\b)");
    static const std::regex built(R"re((^|\n)(\./|\$\{\{ *github\.workspace *\}\}/)?build(/|\n|$))re");
    Breaches breaches;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/")) {
        continue;
      }
      constexpr const char* kGo = "actions/setup-go@"; // the one of our tools that saves unless told not to
      for (std::size_t at = text.find(kGo); at != std::string::npos; at = text.find(kGo, at + 1)) {
        if (!std::regex_search(text.substr(at, text.find("uses:", at) - at), off)) {
          const int line = 1 + static_cast<int>(std::count(text.begin(), text.begin() + static_cast<long>(at), '\n'));
          breaches.push_back({file, line, "actions/setup-go saves in the cache itself", kWhy, "Give it cache: false."});
        }
      }
    }
    std::map<std::string, Entry> kinds; // of each kind the first step that names it
    for (const Entry& entry : Entries(checkout)) {
      const auto tell = [&](const std::string& what, const std::string& why, const std::string& instead) {
        breaches.push_back({entry.file, entry.line, what, why, instead});
      };
      if (std::regex_search(entry.uses, saves)) {
        tell(
          "it saves in the cache itself", kWhy, "Take $/.github/actions/save-cache, and actions/cache/restore to read."
        );
      }
      if (std::regex_search(entry.paths, built)) {
        tell(
          "it stores what the build made",
          "a check could run the program of another commit",
          "Build it in the run that tests it."
        );
      }
      const std::string kind = entry.key.substr(0, entry.key.find("${{"));
      const auto [known, fresh] = kinds.try_emplace(kind, entry);
      if (fresh) {
        continue;
      }
      const std::string there = " in " + known->second.file;
      if (entry.paths != known->second.paths) {
        tell(
          "the paths of " + kind + " are not those" + there,
          "GitHub makes them a part of the name, so the one never finds what the other saved",
          "Write the same paths in the same order."
        );
      }
      if (entry.key.contains("hashFiles(") && Formula(entry.key) != Formula(known->second.key)) {
        tell(
          "the key of " + kind + " is " + Formula(entry.key) + ", and" + there + " " + Formula(known->second.key),
          kWhy,
          "One content has one key: write the same formula."
        );
      }
    }
    // The job that deletes what was replaced keeps the entries whose keys it names; by an old formula it keeps no room.
    if (const auto fills = checkout.find(kFills); fills != checkout.end()) {
      static const std::regex kept(R"((?:^|\n) {12}([a-z-]+-) (\1.+))");
      const std::string& text = fills->second;
      int named = 0;
      for (std::sregex_iterator it(text.begin(), text.end(), kept), end; it != end; ++it, ++named) {
        const std::string key = (*it)[2];
        const auto known = kinds.find(key.substr(0, key.find("${{")));
        if (known == kinds.end() || Formula(key) != Formula(known->second.key)) {
          breaches.push_back(
            {kFills, 0, "it keeps " + key + ", which no step saves", kWhy, "Write the key as the step does."}
          );
        }
        // Windows saves this one, and the job runs on Linux: only a file with the same line ends there gives one name.
        static const std::regex files(R"('([^'*]+)')");
        const auto attributes = checkout.find(".gitattributes");
        const std::string ends = attributes == checkout.end() ? "" : attributes->second;
        for (std::sregex_iterator file(key.begin(), key.end(), files); key.starts_with("windows-") && file != end;
             ++file) {
          const std::string path = (*file)[1];
          if (!ends.contains("\n" + path + " text eol=lf")) {
            breaches.push_back(
              {".gitattributes",
               0,
               path + " has other line ends on Windows",
               "the name of " + key.substr(0, key.find("${{")) + " is another one on Linux, so no old entry is deleted",
               "Add the line `" + path + " text eol=lf`."}
            );
          }
        }
      }
      if (named < 4) {
        breaches.push_back({kFills, 0, "this rule no longer sees which entries it keeps", kWhy, "Mend this rule."});
      }
    }
    if (kinds.size() < 5) {
      breaches.push_back({kSave, 0, "this rule no longer sees the entries of the cache", kWhy, "Mend this rule."});
    }
    // Whether each step of the one action asks for the default branch.
    const auto action = checkout.find(kSave);
    const std::string text = action == checkout.end() ? "" : action->second;
    const auto count = [&](const std::string& part) {
      int times = 0;
      for (std::size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) {
        ++times;
      }
      return times;
    };
    const int steps = count("\n      uses: ") + count("\n      shell: ");
    if (
      steps == 0 ||
      steps !=
        count("github.ref == format('refs/heads/{0}', github.event.repository.default_branch) &&\n        contains(")
    ) {
      breaches.push_back(
        {kSave, 0, "a step runs on another branch than the default one", kWhy, "Give it that condition."}
      );
    }
    return breaches;
  }

  /**
   * The mode of each workflow: `read` where a job touches the cache, `none` where none does, and `write` only in a job
   * that saves through the one saving action, takes the commit of its run and is started by an event that nobody from
   * outside can cause on the default branch. It reads the one form in which the workflows are written, and refuses
   * another. What the modes allow:
   * https://docs.github.com/en/actions/reference/workflows-and-actions/dependency-caching
   */
  Breaches CacheModes(
    const Texts& checkout
  )
  {
    struct Job
    {
      std::string id;
      int line = 0;
      std::string mode;
      bool reads = false;
      bool saves = false;
      bool savesFiles = false;
      bool other = false;
    };
    static const std::regex mode_of(R"(^( {4})?cache-mode: *([^#]*[^# ])? *(#.*)?$)");
    static const std::regex head(R"(^  ([A-Za-z0-9_-]+): *(#.*)?$)");
    static const std::regex event(R"(^  ([a-z_]+): *(\[.*\] *)?(#.*)?$)");
    static const std::regex below(R"(^(    | *#))");
    static const std::regex uses(R"(^ +(- )?uses: *["']?([^"' ]+))");
    static const std::regex ref(R"(^ +ref:)");
    static const std::set<std::string> ours = {"push", "pull_request", "schedule", "workflow_dispatch"};
    static const std::set<std::string> modes = {"read", "write", "none"};
    const auto does = [&](const std::string& used, const std::string& what) { // itself, or an action of ours that does
      if (used.starts_with(what)) {
        return true;
      }
      const auto action = used.starts_with("$/") ? checkout.find(used.substr(2) + "/action.yml") : checkout.end();
      return action != checkout.end() && action->second.contains("uses: " + what);
    };
    Breaches breaches;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/workflows/") || !(file.ends_with(".yml") || file.ends_with(".yaml"))) {
        continue;
      }
      const auto tell = [&](int line, const std::string& what, const std::string& todo) {
        breaches.push_back({file, line, what, kWhy, todo});
      };
      std::string top;
      int top_line = 0;
      std::string foreign; // an event that is not one of ours
      bool events = false;
      std::vector<Job> jobs;
      std::string part; // the key of the first column that the line belongs to
      int number = 0;
      std::istringstream lines(text);
      for (std::string line; std::getline(lines, line);) {
        ++number;
        if (line.empty() || line.starts_with('#')) {
          continue;
        }
        std::smatch found;
        if (line.front() != ' ') {
          part = line.substr(0, line.find(':'));
        }
        if (std::regex_match(line, found, mode_of)) {
          const std::string mode = found[2].str();
          if (!modes.contains(mode)) {
            tell(number, "it has the cache mode \"" + mode + "\"", "Write read, write or none, without quotes.");
          }
          if (found[1].matched && !jobs.empty()) {
            jobs.back().mode = mode;
          } else {
            top = mode;
            top_line = number;
          }
        } else if (part == "on" && line.front() == ' ' && !std::regex_search(line, below)) {
          events = true;
          const bool plain = std::regex_match(line, found, event);
          if (!plain || !ours.contains(found[1].str())) {
            foreign = plain ? found[1].str() : "an event that this rule cannot read";
          }
        } else if (part == "jobs" && std::regex_match(line, found, head)) {
          jobs.push_back({found[1].str(), number});
        } else if (part == "jobs" && !jobs.empty()) {
          Job& job = jobs.back();
          if (std::regex_search(line, found, uses)) {
            job.reads = job.reads || does(found[2].str(), "actions/cache/restore@");
            const bool saves = does(found[2].str(), "$/.github/actions/save-cache");
            job.saves = job.saves || saves;
            // That one saves nothing in a run that somebody started, the only one that has another commit.
            job.savesFiles = job.savesFiles || (saves && found[2].str() != kKeep);
          }
          job.other = job.other || std::regex_search(line, ref);
        }
      }
      if (!events) {
        foreign = "an event that this rule cannot read";
      }
      if (jobs.empty()) {
        tell(0, "its jobs stand in a form that this rule cannot read", "Write jobs: and each job as the others do.");
      }
      const bool touches = std::ranges::any_of(jobs, [](const Job& job) {
        return job.reads || job.saves;
      });
      if (top.empty()) {
        tell(0, "it states no cache mode", "Write cache-mode: read, or none where no job touches the cache.");
      } else if (top == "write") {
        tell(top_line, "it lets every job write the cache", "Write cache-mode: read at the top.");
      } else if (top != (touches ? "read" : "none")) {
        tell(top_line, "its cache mode does not fit its jobs", "Match cache-mode to what its jobs do.");
      }
      for (const Job& job : jobs) {
        const std::string& mode = job.mode.empty() ? top : job.mode;
        const std::string name = "job " + job.id;
        if (job.saves && mode != "write") {
          tell(job.line, name + " saves in the cache without the right to", "Give it cache-mode: write.");
        }
        if (job.reads && mode == "none") {
          tell(job.line, name + " reads the cache without the right to", "Give it cache-mode: read.");
        }
        if (mode != "write") {
          continue;
        }
        if (!job.saves) {
          tell(job.line, name + " may write the cache and does not save", "Take cache-mode: write away from it.");
        }
        if (job.other && job.savesFiles) {
          tell(job.line, name + " may write the cache and names a commit", "Let it take the commit of its run.");
        }
        if (!foreign.empty()) {
          tell(
            job.line, name + " may write the cache in a run by " + foreign, "Save in a run by a push or a schedule."
          );
        }
      }
    }
    return breaches;
  }

  /**
   * The rows of cmake/settings/cache.cmake against the steps that save: each kind has its row with who saves it, all
   * rows together are below what GitHub gives, and the workflow that deletes starts behind each one that saves often.
   */
  Breaches KindsWithoutARow(
    const Texts& checkout
  )
  {
    static const std::regex row(
      R"re((?:^|\n)scfa_cache_kind\(([a-z0-9-]+-) WRITER ((?:[a-z-]+\.yml ?)+)MOST ([0-9]+)([^\n]*))re"
    );
    static const std::regex named(R"(\b([a-z-]+): ([a-z0-9-]+)\n)");
    struct Kind
    {
      std::set<std::string> writers;
      bool replaced = false;
    };
    std::map<std::string, Kind> kinds;
    int megabytes = 0;
    Breaches breaches;
    const auto list = checkout.find(kKinds);
    const std::string text = list == checkout.end() ? "" : list->second;
    for (std::sregex_iterator it(text.begin(), text.end(), row), end; it != end; ++it) {
      Kind& kind = kinds[(*it)[1]];
      kind.replaced = (*it)[4].str().contains("NEWEST_OF");
      std::istringstream writers((*it)[2]);
      for (std::string writer; writers >> writer;) {
        kind.writers.insert(".github/workflows/" + writer);
      }
      megabytes += std::stoi((*it)[3]);
    }
    if (megabytes == 0 || megabytes > 10240) {
      breaches.push_back(
        {kKinds,
         0,
         "its rows allow " + std::to_string(megabytes) + " MB of 10240",
         kWhy,
         "Take room from another kind."}
      );
    }
    std::map<std::string, std::set<std::string>> savers; // of each kind, also through an action of ours
    const auto uses = [&](const std::string& action, const std::string& kind) {
      for (const auto& [file, workflow] : checkout) {
        if (file.starts_with(".github/workflows/") && workflow.contains("uses: " + action + "\n")) {
          savers[kind].insert(file);
        }
      }
    };
    for (const Entry& entry : Entries(checkout)) {
      if (!entry.uses.contains("actions/save-cache")) {
        continue;
      }
      std::string kind = entry.key.substr(0, entry.key.find("${{"));
      if (kind.empty()) { // game-hosting.yml: its first part comes from a step, which writes go-<system>
        kind = "go-";
      }
      if (entry.file.starts_with(".github/actions/")) {
        uses("$/" + entry.file.substr(0, entry.file.rfind('/')), kind);
      } else {
        savers[kind].insert(entry.file);
      }
    }
    const auto deletes = checkout.find(kDeletes);
    const std::string starts =
      deletes == checkout.end() ? "" : deletes->second.substr(0, deletes->second.find("\njobs:"));
    for (const auto& [kind, files] : savers) {
      const auto known = kinds.find(kind);
      if (known == kinds.end()) {
        breaches.push_back(
          {*files.begin(), 0, "it saves " + kind + ", which has no row", kWhy, "Add it to " + std::string(kKinds)}
        );
        continue;
      }
      if (files != known->second.writers) {
        breaches.push_back(
          {kKinds, 0, "the row of " + kind + " names other workflows than save it", kWhy, "Name each."}
        );
      }
      for (const std::string& file : files) {
        const auto saver = checkout.find(file);
        const std::string name = saver->second.substr(0, saver->second.find('\n')).substr(6);
        if (known->second.replaced && kind != "client-size-" && !starts.contains('"' + name + '"')) {
          breaches.push_back(
            {kDeletes, 0, "nothing deletes what " + name + " replaced", kWhy, "Name it behind `workflows:`."}
          );
        }
      }
    }
    for (const auto& [kind, known] : kinds) {
      if (!savers.contains(kind)) {
        breaches.push_back({kKinds, 0, "nobody saves " + kind, kWhy, "Take its row away."});
      }
    }
    return breaches;
  }

  /**
   * A workflow that compiles through the cache takes the code by our action, saves by ours, and is one of two.
   */
  Breaches CompiledCodeElsewhere(
    const Texts& checkout
  )
  {
    static const std::set<std::string> known = {
      ".github/workflows/linux-client.yml", ".github/workflows/asan.yml", ".github/workflows/android-client.yml"
    };
    constexpr const char* kDesync = "an object of other code there is a desync that nobody looks for";
    const auto count = [](const std::string& text, const std::string& part) {
      int times = 0;
      for (std::size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) {
        ++times;
      }
      return times;
    };
    Breaches breaches;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/") || file.contains("compiled-code/")) {
        continue;
      }
      const int takes = count(text, std::string("uses: ") + kTake + "\n");
      const int configures = count(text, "-DSCFA_COMPILER_CACHE=ON");
      const int keeps = count(text, std::string("uses: ") + kKeep + "\n");
      if (!known.contains(file) && (takes + configures + keeps > 0 || text.contains("objects-${{"))) {
        breaches.push_back({file, 0, "it takes compiled code from the cache", kDesync, "Compile everything there."});
      } else if (takes != configures || takes != keeps) {
        breaches.push_back(
          {file,
           0,
           "it takes compiled code, configures for it and keeps it at different places",
           "the build compiles everything, and nobody notices",
           "Give each such job compiled-code, -DSCFA_COMPILER_CACHE=ON and keep-compiled-code."}
        );
      } else if (known.contains(file) && takes == 0) {
        breaches.push_back({file, 0, "this rule no longer sees who takes compiled code", kDesync, "Mend this rule."});
      }
    }
    return breaches;
  }

  /**
   * The lists behind `paths:` of a workflow, one for each event that has its own, and whether a form stands there that
   * this rule cannot read.
   */
  std::pair<std::vector<std::vector<std::string>>, bool> Filters(
    const std::string& text
  )
  {
    static const std::regex entry(R"re(^      - +["']?([^"'#\s]+))re");
    static const std::regex quoted(R"re('([^']+)'|"([^"]+)")re");
    static const std::regex key(R"re(^\s*(?:[\s{,][^#\n]*)?paths(-ignore)?:)re");
    static const std::regex form(R"re(^    paths:(?: &paths| \*paths| \[.*\])?(?: +#.*)?$)re");
    std::vector<std::vector<std::string>> filters;
    std::istringstream lines(text);
    bool inside = false;
    bool badForm = false;
    for (std::string line; std::getline(lines, line) && !line.starts_with("jobs:");) {
      badForm = badForm || (std::regex_search(line, key) && !std::regex_match(line, form));
      std::smatch found;
      if (line.starts_with("    paths: *")) { // the list of the event above
        inside = false;
      } else if (line.starts_with("    paths:")) {
        filters.emplace_back();
        inside = !line.contains('[');
        const std::string one = line.contains('[') ? line.substr(0, line.find(']') + 1) : line;
        for (std::sregex_iterator it(one.begin(), one.end(), quoted), end; it != end; ++it) {
          filters.back().push_back((*it)[1].matched ? (*it)[1] : (*it)[2]);
        }
      } else if (inside && std::regex_search(line, found, entry)) {
        filters.back().push_back(found[1]);
      } else if (inside && line.find_first_not_of(' ') < 6 && !line.contains(" #")) {
        inside = false;
      }
    }
    return {filters, badForm};
  }

  /**
   * As GitHub does it: `**` takes folders too and `*` does not, and the last pattern that fits decides, where one with
   * `!` takes out.
   */
  bool Covers(
    const std::vector<std::string>& filter,
    const std::string& path
  )
  {
    bool covered = false;
    for (const std::string& pattern : filter) {
      const bool out = pattern.starts_with('!');
      std::string text;
      for (std::size_t at = out ? 1 : 0; at < pattern.size(); ++at) {
        const std::string rest = pattern.substr(at);
        if (rest.starts_with("**/")) {
          text += "(.*/)?";
          at += 2;
        } else if (rest.starts_with("**")) {
          text += ".*";
          ++at;
        } else if (rest[0] == '*') {
          text += "[^/]*";
        } else if (std::string(".+()?").contains(rest[0])) {
          text += std::string("\\") + rest[0];
        } else {
          text += rest[0];
        }
      }
      if (std::regex_match(path, std::regex(text))) {
        covered = !out;
      }
    }
    return covered;
  }

  /**
   * A build that reads a file which its filter leaves out goes unchecked when that file changes.
   *
   * CMake files include one another, so a list of single ones forgets the next. Each workflow that configures names
   * the whole of cmake/, one that uses our actions the whole of theirs, and nothing is taken out of these folders.
   */
  Breaches ReadAndNotNamed(
    const Texts& checkout
  )
  {
    constexpr const char* kUnseen = "a change of that file is checked by nobody";
    // What the build reads from docs: outside src, so whoever lists the folders of the sources forgets it.
    static const std::regex read(R"(\}/(docs/[^"\s)]+))");
    std::set<std::string> docs;
    for (const auto& [file, text] : checkout) {
      if (
        file == "CMakeLists.txt" ||
        (file.starts_with("cmake/") && !file.contains("/launch/") && file.ends_with(".cmake"))
      ) {
        for (std::sregex_iterator it(text.begin(), text.end(), read), end; it != end; ++it) {
          docs.insert((*it)[1]);
        }
      }
    }
    Breaches breaches;
    if (!docs.contains("docs/reference/SWITCHES.md")) {
      breaches.push_back({"cmake/ScfaBuildInfo.cmake", 0, "this rule no longer sees SWITCHES.md", kUnseen, "Mend it."});
    }
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/workflows/")) {
        continue;
      }
      const auto [filters, badForm] = Filters(text);
      const auto miss = [&](const std::string& what, const std::string& cure) {
        breaches.push_back({file, 0, what, kUnseen, cure});
      };
      if (badForm) {
        miss("it filters in a form that this rule cannot read", "List what starts it under `paths:`, one in a line.");
      }
      static const std::regex configures(
        R"(\bcmake +--preset |ScfaCheckPresets\.cmake|\bscfa(\.cmd)? ((build|test)\b|check (?!script-lint|check-files|--)))"
      );
      const bool builds = std::regex_search(text, configures);
      std::set<std::string> folders;
      // x87-reference.yml names each file that its three programs are made of, and scfa_x87_workflow_tests, which it
      // runs first, compares that list with the build's own (cmake/ScfaX87.cmake).
      if (builds && file != ".github/workflows/x87-reference.yml") {
        folders.insert("cmake/");
      }
      if (std::regex_search(text, std::regex(R"re(uses: *["']?\$/.github/actions/)re"))) {
        folders.insert(".github/actions/");
      }
      for (const std::vector<std::string>& filter : filters) {
        if (!folders.empty() && std::ranges::any_of(filter, [](const std::string& entry) {
          return entry.starts_with('!');
        })) {
          miss("it takes files out again", "Remove every `!` entry: name what starts it, and nothing taken out.");
        }
        for (const std::string& folder : folders) {
          if (!std::ranges::contains(filter, folder + "**")) {
            miss("its filter leaves out a part of " + folder, "Add `" + folder + "**` under `paths:`, without `!`.");
          }
        }
      }
      if (!builds || file.ends_with("/build-settings.yml")) { // that one: below
        continue;
      }
      // Two libraries with their tests: it names their patches and what brings them, and nothing of the others.
      const bool of_libraries = file == ".github/workflows/net-compat.yml";
      std::set<std::string> wanted{"CMakeLists.txt", "CMakePresets.json"};
      if (!of_libraries) {
        wanted.insert(docs.begin(), docs.end()); // cmake/ScfaBuildInfo.cmake, a step of nearly every program
        wanted.insert({".gitmodules", "dependencies/zlib", "dependencies/patches/x.patch"});
      }
      if (text.contains("runs-on: windows")) {
        wanted.insert("tests/CMakeLists.txt"); // cmake/ScfaPosix.cmake has the tests of the other systems
      }
      if (file.ends_with("/windows-commands.yml")) {
        wanted.erase("docs/reference/SWITCHES.md"); // its few programs do without the step
      }
      if (!text.contains("-DSCFA_LINUX_CLIENT=ON") && !file.ends_with("/android-client.yml")) {
        wanted.erase("docs/images/logo.png"); // the icon of these two clients
      }
      for (const std::vector<std::string>& filter : filters) {
        for (const std::string& path : wanted) {
          if (!Covers(filter, path)) {
            breaches.push_back({file, 0, "its filter leaves out " + path, kUnseen, "Add it under `paths:`."});
          }
        }
      }
    }
    // It configures every preset by a script of its own and builds nothing.
    if (const auto settings = checkout.find(".github/workflows/build-settings.yml"); settings != checkout.end()) {
      for (const std::vector<std::string>& filter : Filters(settings->second).first) {
        for (const auto& [file, text] : checkout) {
          if (file.ends_with("CMakeLists.txt") && !Covers(filter, file)) {
            breaches.push_back(
              {settings->first, 0, "its filter leaves out " + file, kUnseen, "Add it under `paths:`."}
            );
          }
        }
      }
    }
    return breaches;
  }

  /**
   * The words of the CMake files' variables, each with the file it stands in.
   */
  using Variables = std::map<std::string, std::vector<std::pair<std::string, std::string>>>;

  /**
   * The paths from the root that `word` of the CMake file `file` stands for, more than one for a list or a loop.
   */
  std::vector<std::string> PathsOf(
    const std::string& word,
    const std::string& file,
    const Variables& variables,
    const int depth = 0
  )
  {
    namespace fs = std::filesystem;
    static const std::regex variable(R"re(\$\{(\w+)\})re");
    const std::string folder = "@/" + fs::path(file).parent_path().generic_string();
    std::smatch found;
    if (!std::regex_search(word, found, variable)) {
      const std::string path = word.starts_with("@/") ? word : folder + "/" + word;
      return {fs::path(path.substr(2)).lexically_normal().generic_string()};
    }
    std::vector<std::pair<std::string, std::string>> values;
    const std::string name = found[1];
    if (name == "PROJECT_SOURCE_DIR" || name == "CMAKE_SOURCE_DIR") {
      values.emplace_back(file, "@");
    } else if (name == "CMAKE_CURRENT_LIST_DIR" || name == "CMAKE_CURRENT_SOURCE_DIR") {
      values.emplace_back(file, folder);
    } else if (const auto known = variables.find(name); known != variables.end() && depth < 8) {
      values = known->second;
    }
    std::vector<std::string> paths;
    for (const auto& [where, value] : values) {
      const std::string text = found.prefix().str() + value + found.suffix().str();
      // A folder of its own file stays that, whoever uses the variable.
      std::ranges::copy(
        PathsOf(text, found[0] == word ? where : file, variables, depth + 1), std::back_inserter(paths)
      );
    }
    return paths;
  }

  /**
   * The text of a source as `checkout` has it, else as it is on the disk; null for a file that is not there.
   */
  const std::string* SourceText(
    const Texts& checkout,
    const std::string& path
  )
  {
    static Texts read;
    static std::set<std::string> absent;
    if (const auto given = checkout.find(path); given != checkout.end()) {
      return &given->second;
    }
    if (!read.contains(path) && !absent.contains(path)) {
      if (std::filesystem::is_regular_file(kSource / path)) {
        Read(read, path);
      } else {
        absent.insert(path);
      }
    }
    const auto known = read.find(path);
    return known == read.end() ? nullptr : &known->second;
  }

  /**
   * What a source says of other files: those it includes, and those of the repository that it opens while it runs.
   */
  struct Mentioned
  {
    std::vector<std::string> included;
    std::vector<std::string> opened; ///< from the root, of a name put together at run time the folder alone
    bool unread = false;             ///< it uses SCFA_SOURCE_DIR in a way that this rule cannot follow
  };

  Mentioned MentionedIn(
    const std::string& text
  )
  {
    static const std::regex include(R"re(^\s*#\s*include\s*["<]([^">]+)[">])re");
    // SCFA_SOURCE_DIR "/a/b", std::string(SCFA_SOURCE_DIR) + "/a", std::filesystem::path(SCFA_SOURCE_DIR) / "a" / "b",
    // and the same behind kSource, the one name that two test programs give it, or the folder of the Lua tests.
    static const std::regex root(
      R"re(\b(SCFA_SOURCE_DIR|SCFA_TEST_LUA_DIR|kSource)\b\)?((?:\s*[/+]?\s*"[^"\n]*")*))re"
    );
    static const std::regex literal(R"re("([^"\n]*)")re");
    Mentioned all;
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);) {
      std::smatch found;
      if (line.contains("include") && std::regex_search(line, found, include)) {
        all.included.push_back(found[1]);
      }
    }
    if (!text.contains("SCFA_SOURCE_DIR") && !text.contains("SCFA_TEST_LUA_DIR") && !text.contains("kSource")) {
      return all;
    }
    for (std::sregex_iterator it(text.begin(), text.end(), root), end; it != end; ++it) {
      const std::string names = (*it)[2];
      if (names.empty()) { // a path in a variable, or this macro under a name that is not followed
        const bool isNamed = it->position() > 10 && text.substr(it->position() - 10, 10) == "kSource = ";
        all.unread = all.unread || ((*it)[1] == "SCFA_SOURCE_DIR" && !isNamed);
        continue;
      }
      std::filesystem::path path = (*it)[1] == "SCFA_TEST_LUA_DIR" ? "tests/lua" : "";
      for (std::sregex_iterator name(names.begin(), names.end(), literal); name != end; ++name) {
        const std::string part = (*name)[1];
        path /= part.substr(std::min(part.find_first_not_of('/'), part.size()));
      }
      std::string file = path.lexically_normal().generic_string();
      file.erase(file.find_last_not_of('/') + 1);
      all.opened.push_back(std::move(file));
    }
    return all;
  }

  /**
   * What MentionedIn says of a file of the disk, each gone through once however many programs have it. Null for a file
   * that is not there.
   */
  const Mentioned* MentionedBy(
    const Texts& checkout,
    const std::string& path
  )
  {
    static std::map<std::string, Mentioned> known;
    static std::map<std::string, Mentioned> given; // its text can differ in the next checkout
    const std::string* const text = SourceText(checkout, path);
    if (text == nullptr) {
      return nullptr;
    }
    if (checkout.contains(path)) {
      return &(given[path] = MentionedIn(*text));
    }
    const auto [at, isNew] = known.try_emplace(path);
    if (isNew) {
      at->second = MentionedIn(*text);
    }
    return &at->second;
  }

  /**
   * The files of a program.
   */
  struct Files
  {
    std::set<std::string> compiled;
    std::map<std::string, std::string> opened; ///< each with the file that opens it
    std::set<std::string> unread;              ///< Mentioned::unread
  };

  /**
   * `sources` and every file of ours that they include, one through the other, without those that `skipped` fits, and
   * what they open.
   */
  Files WithIncludes(
    const Texts& checkout,
    std::vector<std::string> sources,
    const std::regex& skipped
  )
  {
    Files all;
    std::set<std::string>& files = all.compiled;
    while (!sources.empty()) {
      const std::string path = sources.back();
      sources.pop_back();
      const Mentioned* const says =
        files.contains(path) || std::regex_search(path, skipped) ? nullptr : MentionedBy(checkout, path);
      if (says == nullptr) {
        continue;
      }
      files.insert(path);
      if (!path.starts_with("tests/launch/")) { // the job `rules` runs these for every change: check-files.yml
        for (const std::string& file : says->opened) {
          all.opened.emplace(file, path);
        }
        if (says->unread) {
          all.unread.insert(path);
        }
      }
      for (const std::string& name : says->included) {
        for (const std::string& folder :
             {std::filesystem::path(path).parent_path().generic_string(),
              std::string("src"),
              std::string("tests"),
              std::string("tools")}) {
          const std::string file = std::filesystem::path(folder + "/" + name).lexically_normal().generic_string();
          if (SourceText(checkout, file) != nullptr) {
            sources.push_back(file);
            break;
          }
        }
      }
    }
    return all;
  }

  /**
   * The build files of the tools and the lists of the engine's sources, which the other rules do not read.
   */
  const Texts& OtherBuildFiles()
  {
    static const Texts texts = [] {
      Texts all;
      for (const char* const part : {"tools", "src"}) {
        Read(all, part, std::regex(R"re((.*/)?CMakeLists\.txt|.*\.cmake)re"));
      }
      return all;
    }();
    return texts;
  }

  /**
   * Some workflows build a few programs and name the files that start them. A test that includes one more file then
   * still passes, and a change of that file starts nothing (issue #1438). So does one that a test opens while it runs
   * (issue #1500), and that one is looked for in every workflow that has a list of paths and runs the test.
   *
   * The programs' files come from the CMake files, and what they include from the sources themselves. Of what a program
   * links besides, only the engine's parts are followed (cmake/ScfaEngineParts.cmake). What a test opens is the text
   * behind SCFA_SOURCE_DIR in its sources, and each path that the build gives it by a definition.
   * Of macos-vulkan.yml only the opened files: other checks run the same tests for each change of a compiled one.
   */
  Breaches ReadByATestAndNotNamed(
    const Texts& checkout
  )
  {
    constexpr const char* kUnseen = "a change of that file can break these tests, and this workflow doesn't start";
    /**
     * It is not run there, and its rows for the simulation include 150 headers of it: with those the workflow would
     * start for nearly every change. So only its own files count.
     */
    constexpr const char* kOnlyBuilt = "scfa_difffuzz";
    Variables variables;
    std::map<std::string, std::vector<std::pair<std::string, std::string>>> programs;
    std::map<std::string, std::map<std::string, std::string>> given; // by program, a path and the build file with it
    std::vector<Command> engineParts;
    Texts buildFiles = checkout;
    buildFiles.insert(OtherBuildFiles().begin(), OtherBuildFiles().end());
    for (const auto& [file, text] : buildFiles) {
      if (!file.ends_with("CMakeLists.txt") && !file.ends_with(".cmake")) {
        continue;
      }
      for (const Command& command : ReadCMake(file, text)) {
        if (command.name == "scfa_engine_parts") {
          engineParts.push_back(command);
          continue;
        }
        if (command.name == "target_compile_definitions") { // SCFA_WATER_HD_FX="${PROJECT_SOURCE_DIR}/data/..."
          for (const rules::Word& word : command.words) {
            static const std::regex path(R"re(^\w+=[\\"]*\$\{(?:PROJECT|CMAKE)_SOURCE_DIR\}/([^"\\]+)[\\"]*$)re");
            std::smatch found;
            if (std::regex_match(word.text, found, path)) {
              given[command.At(0)].emplace(found[1], file);
            }
          }
          continue;
        }
        if (command.name == "file" && command.At(0) == "GLOB") { // the Linux builds name most tests' files this way
          static const std::regex tests(R"re(\}/(tests/[\w/-]+)/(\w*)\*\.cpp$)re");
          const std::string pattern = command.At(2);
          std::smatch found;
          if (std::regex_search(pattern, found, tests)) {
            for (const auto& entry : std::filesystem::directory_iterator(kSource / found[1].str())) {
              const std::string name = entry.path().filename().string();
              if (name.starts_with(found[2].str()) && name.ends_with(".cpp")) {
                variables[command.At(1)].emplace_back(file, "${PROJECT_SOURCE_DIR}/" + found[1].str() + "/" + name);
              }
            }
          }
          continue;
        }
        const bool program = command.name == "add_executable" || command.name == "target_sources";
        const bool list = command.name == "list" && command.At(0) == "APPEND";
        if (!program && !list && command.name != "set" && command.name != "foreach") {
          continue;
        }
        auto& words = program ? programs[command.At(0)] : variables[command.At(list ? 1 : 0)];
        for (std::size_t at = list ? 2 : 1; at < command.words.size(); ++at) {
          words.emplace_back(file, command.At(at));
        }
      }
    }
    for (const Command& command : engineParts) {
      bool folder = false;
      for (std::size_t at = 1; at < command.words.size(); ++at) {
        const std::string word = command.At(at);
        if (word == "FOLDERS" || word == "FILES") {
          folder = word == "FOLDERS";
          continue;
        }
        for (const auto& [file, engine] : variables["SCFA_ENGINE_SOURCES"]) {
          if (folder ? engine.starts_with(word + "/") : engine == word) {
            programs[command.At(0)].emplace_back(file, engine);
          }
        }
      }
    }
    static const std::regex source(R"re(.*\.(cpp|cc|c|mm|m))re");
    static const std::regex target(R"re(--target ([^\n|&)]+))re");
    static const std::regex elsewhere(R"re(/(posix|linux|macos|android)/|(Posix|Linux|Macos|Android)\w*\.\w+$)re");
    static const std::regex check(R"re(scfa(\.cmd)? check ([\w-]+))re"); // which has the targets in a file of its own
    Breaches breaches;
    for (const char* const name :
         {"graphics-tests.yml", "net-compat.yml", "release-checks.yml", "windows-commands.yml"}) {
      const std::string workflow = std::string(".github/workflows/") + name;
      const std::string& text = checkout.at(workflow);
      std::string steps = text;
      for (std::sregex_iterator it(text.begin(), text.end(), check), end; it != end; ++it) {
        if (
          const auto found = buildFiles.find("cmake/launch/checks/" + (*it)[2].str() + ".cmake");
          found != buildFiles.end()
        ) {
          steps += found->second;
        }
      }
      std::set<std::string> built;
      for (std::sregex_iterator it(steps.begin(), steps.end(), target), end; it != end; ++it) {
        std::istringstream words((*it)[1].str());
        std::copy(std::istream_iterator<std::string>(words), {}, std::inserter(built, built.end()));
      }
      if (built.empty()) {
        breaches.push_back({workflow, 0, "this rule no longer sees what it builds", kUnseen, "Mend this rule."});
      }
      const std::vector<std::vector<std::string>> filters = Filters(text).first;
      std::map<std::string, std::string> missing; // the file and the first program that has it
      for (const std::string& program : built) {
        std::vector<std::string> sources;
        for (const auto& [file, word] : programs[program]) {
          for (const std::string& path : PathsOf(word, file, variables)) {
            if (std::regex_match(path, source)) {
              sources.push_back(path);
            }
          }
        }
        const std::set<std::string> files = program == kOnlyBuilt ? std::set(sources.begin(), sources.end())
                                                                  : WithIncludes(checkout, sources, elsewhere).compiled;
        if (files.empty()) {
          breaches.push_back(
            {workflow, 0, "this rule no longer finds the sources of " + program, kUnseen, "Mend this rule."}
          );
        }
        for (const std::string& file : files) {
          if (!std::ranges::all_of(filters, [&](const std::vector<std::string>& filter) {
            return Covers(filter, file);
          })) {
            missing.emplace(file, program);
          }
        }
      }
      for (const auto& [file, program] : missing) {
        breaches.push_back(
          {workflow, 0, "its filter leaves out " + file + " of " + program, kUnseen, "Add it under `paths:`."}
        );
      }
    }

    // ---- What a test opens, in each workflow with a list that runs it ----
    std::set<std::string> untold; // said once, whichever workflows run the test
    for (const auto& [workflow, text] : checkout) {
      const std::vector<std::vector<std::string>> filters =
        workflow.starts_with(".github/workflows/") ? Filters(text).first : std::vector<std::vector<std::string>>{};
      if (filters.empty()) {
        continue;
      }
      std::string steps; // without the remarks, which name programs too
      std::istringstream lines(text.substr(std::min(text.find("\njobs:"), text.size())));
      for (std::string line; std::getline(lines, line);) {
        const std::size_t remark = line.find("# ");
        steps += line.substr(0, remark) + "\n";
      }
      for (std::sregex_iterator it(text.begin(), text.end(), check), end; it != end; ++it) {
        const auto found = buildFiles.find("cmake/launch/checks/" + (*it)[2].str() + ".cmake");
        steps += found == buildFiles.end() ? "" : found->second;
      }
      static const std::regex name(R"re(\bscfa_\w*tests\b)re");
      static const std::regex wholeTest(R"re(\bscfa(\.cmd)? test (memory|shipped|races|coverage|release|dev)\b)re");
      std::set<std::string> run;
      for (std::sregex_iterator it(steps.begin(), steps.end(), name), end; it != end; ++it) {
        run.insert(it->str());
      }
      if (run.contains("scfa_tests") || std::regex_search(steps, wholeTest)) { // cmake/ScfaTests.cmake: all of them
        for (const auto& [program, words] : programs) {
          if (std::regex_match(program, name)) {
            run.insert(program);
          }
        }
      }
      static const std::regex engine("^(src|dependencies)/"); // it is not given the macro
      const bool windows = steps.contains("runs-on: windows");
      const auto isBuilt = [&](const std::string& file) { // the tests of Windows have files of their own
        return windows || !file.starts_with("tests/") || file.starts_with("tests/setup/");
      };
      // Both repeat on another system tests that linux-client.yml runs for each change of these files.
      const bool isRepeated = workflow.ends_with("/macos-vulkan.yml") || workflow.ends_with("/android-sim.yml");
      std::vector<std::string> sources;
      std::map<std::string, std::string> opened;
      for (const std::string& program : run) {
        for (const auto& [file, word] : programs[program]) {
          for (const std::string& path : isBuilt(file) ? PathsOf(word, file, variables) : std::vector<std::string>{}) {
            if (std::regex_match(path, source)) {
              sources.push_back(path);
            }
          }
        }
        for (const auto& [path, file] : given[program]) {
          if (isBuilt(file) && !file.starts_with("tests/launch/") && !isRepeated) {
            opened.emplace(path, file + " for " + program);
          }
        }
      }
      const Files files = WithIncludes(checkout, sources, engine);
      opened.insert(files.opened.begin(), files.opened.end());
      for (const std::string& file : files.unread) {
        if (untold.insert(file).second) {
          breaches.push_back(
            {file,
             0,
             "it uses SCFA_SOURCE_DIR without a path behind it",
             "nobody can tell which file the test opens, so no workflow is known to start for it",
             "Write the path as text right behind it."}
          );
        }
      }
      for (const auto& [path, who] : opened) {
        const bool folder = std::filesystem::is_directory(kSource / path);
        if (!folder && !checkout.contains(path) && !std::filesystem::is_regular_file(kSource / path)) {
          if (untold.insert(path).second) {
            breaches.push_back(
              {who.substr(0, who.find(' ')),
               0,
               "it opens " + path + ", which is not there",
               "the test reads nothing, or fails where somebody runs it",
               "Name the file by the path that it has now."}
            );
          }
          continue;
        }
        if (!std::ranges::all_of(filters, [&](const std::vector<std::string>& filter) {
          return Covers(filter, folder ? path + "/x" : path);
        })) {
          breaches.push_back(
            {workflow,
             0,
             "its filter leaves out " + path + (folder ? "/**" : "") + ", which a test opens: " + who,
             kUnseen,
             "Add it under `paths:`."}
          );
        }
      }
    }
    return breaches;
  }
} // namespace

TEST(
  ActionsCacheRules,
  OneActionSavesAndOneKeyIsForOneContent
)
{
  ExpectKept(PlacesThatSaveThemselves);
}

TEST(
  ActionsCacheRules,
  OneActionSavesAndOneKeyIsForOneContent_FindsEachWay
)
{
  const auto expect = [](const char* file, const std::string& from, const std::string& to, const std::string& part) {
    SCOPED_TRACE(to);
    ExpectFound(PlacesThatSaveThemselves, Planted(Checkout(), file, from, to), file, part);
  };
  expect(kAndroid, "$/.github/actions/save-cache", "actions/cache/save@x", "it saves in the cache itself");
  expect(kAndroid, "$/.github/actions/save-cache", "actions/cache@x", "it saves in the cache itself");
  expect(
    kAndroid, "          path: dependencies/.downloads\n", "          path: build/a\n", "it stores what the build made"
  );
  expect(kSave, "default_branch)", "other_branch)", "another branch than the default one");
  expect(
    ".github/workflows/game-hosting.yml", "          cache: false", "          x: false", "setup-go saves in the cache"
  );
  expect(
    ".github/workflows/replay-check.yml",
    "key: deps-${{ hashFiles('cmake/settings/tools.cmake') }}",
    "key: deps-${{ hashFiles('cmake/settings/tools.cmake', 'x') }}",
    "the key of deps- is "
  );
  expect(
    ".gitattributes",
    "cmake/settings/tools.cmake text eol=lf",
    "cmake/settings/tools.cmake text",
    "has other line ends on Windows"
  );
  expect(kFills, "gradle-caches-${{ hashFiles(", "gradle-caches-${{ hashFiles('x', ", "it keeps gradle-caches-");
  expect(
    kFills, "path: dependencies/.downloads\n", "path: \"build/linux-x64/headless\"\n", "it stores what the build made"
  );
  expect(
    kFills, "path: dependencies/.downloads\n", "path: ${{ github.workspace }}/build\n", "it stores what the build"
  );
  expect(
    kFills, "            llvm-installer\n", "            llvm\n", "the paths of windows-downloads- are not those in"
  );
  expect(
    kFills, "outputs.windows-llvm }}-${{ hash", "outputs.windows-cmake }}-${{ hash", "the key of windows-downloads- is "
  );
}

TEST(
  ActionsCacheRules,
  CacheModeOfEachWorkflow
)
{
  ExpectKept(CacheModes);
}

TEST(
  ActionsCacheRules,
  CacheModeOfEachWorkflow_FindsEach
)
{
  const auto expect = [](const char* file, const std::string& from, const std::string& to, const std::string& part) {
    SCOPED_TRACE(to);
    ExpectFound(CacheModes, Planted(Checkout(), file, from, to), file, part);
  };
  constexpr const char* kFills = ".github/workflows/cache-downloads.yml";
  constexpr const char* kPlain = ".github/workflows/commit-lint.yml";
  constexpr const char* kReads = ".github/workflows/check-files.yml";
  expect(kAndroid, "cache-mode: read\n", "", "it states no cache mode");
  expect(kFills, "cache-mode: read\n", "cache-mode: write\n", "it lets every job write the cache");
  expect(kFills, "cache-mode: read\n", "cache-mode: read all\n", "it has the cache mode \"read all\"");
  expect(kFills, "    cache-mode: write\n", "    cache-mode: 'write'\n", "it has the cache mode \"'write'\"");
  expect(kFills, "    cache-mode: write\n", "    cache-mode: write-only\n", "it has the cache mode \"write-only\"");
  expect(kPlain, "cache-mode: none\n", "cache-mode: read\n", "its cache mode does not fit its jobs");
  expect(kReads, "cache-mode: read\n", "cache-mode: none\n", "reads the cache without the right to");
  expect(kFills, "    cache-mode: write\n", "", "saves in the cache without the right to");
  expect(kReads, "    runs-on: ", "    cache-mode: write\n    runs-on: ", "may write the cache and does not save");
  expect(
    kFills,
    "          persist-credentials: false\n",
    "          persist-credentials: false\n          ref: refs/heads/other\n",
    "may write the cache and names a commit"
  );
  expect(
    kFills, "  workflow_dispatch:\n", "  workflow_dispatch:\n  issues:\n", "may write the cache in a run by issues"
  );
  expect(kFills, "\non:\n", "\n\"on\":\n", "in a run by an event that this rule cannot read");
  expect(kFills, "  workflow_dispatch:\n", "  'issues':\n", "in a run by an event that this rule cannot read");
  expect(kFills, "\njobs:\n", "\n\"jobs\":\n", "its jobs stand in a form that this rule cannot read");
}

TEST(
  ActionsCacheRules,
  EachEntryHasItsRow
)
{
  ExpectKept(KindsWithoutARow);
}

TEST(
  ActionsCacheRules,
  EachEntryHasItsRow_FindsEach
)
{
  const auto expect = [](const char* file, const std::string& from, const std::string& to, const std::string& part) {
    SCOPED_TRACE(to);
    ExpectFound(KindsWithoutARow, Planted(Checkout(), file, from, to), file, part);
  };
  expect(kKinds, "MOST 1500", "MOST 2500", "its rows allow 11205 MB of 10240");
  expect(kKinds, "WRITER linux-client.yml asan.yml ", "WRITER asan.yml ", "the row of objects- names other workflows");
  expect(kKinds, "scfa_cache_kind(retail- ", "scfa_cache_kind(other- ", "nobody saves other-");
  const std::string save = "save-cache\n        with:\n          path: dependencies/.downloads\n          key: ";
  expect(kFills, save + "deps-", save + "other-", "it saves other-, which has no row");
  expect(kDeletes, "\"AddressSanitizer\", ", "", "nothing deletes what AddressSanitizer replaced");
}

TEST(
  ActionsCacheRules,
  OnlyTheseJobsTakeCompiledCode
)
{
  ExpectKept(CompiledCodeElsewhere);
}

TEST(
  ActionsCacheRules,
  OnlyTheseJobsTakeCompiledCode_FindsEach
)
{
  const auto expect = [](const char* file, const std::string& from, const std::string& to, const std::string& part) {
    SCOPED_TRACE(to);
    ExpectFound(CompiledCodeElsewhere, Planted(Checkout(), file, from, to), file, part);
  };
  constexpr const char* kCheck = ".github/workflows/replay-parity.yml";
  constexpr const char* kPlain = "      - run: cmake --preset linux-clang-x64-release\n";
  expect(
    kCheck,
    kPlain,
    "      - run: cmake --preset linux-clang-x64-release -DSCFA_COMPILER_CACHE=ON\n",
    "it takes compiled"
  );
  expect(kCheck, kPlain, "      - uses: $/.github/actions/compiled-code\n" + std::string(kPlain), "it takes compiled");
  expect(
    ".github/workflows/asan.yml",
    "linux-clang-x64-asan -DSCFA_COMPILER_CACHE=ON",
    "linux-clang-x64-asan",
    "at different"
  );
}

TEST(
  ActionsCacheRules,
  WhatABuildReadsIsInItsFilter
)
{
  ExpectKept(ReadAndNotNamed);
}

TEST(
  ActionsCacheRules,
  WhatABuildReadsIsInItsFilter_FindsEach
)
{
  constexpr const char* kNarrow = ".github/workflows/net-compat.yml";
  const auto expect = [](const char* file, const std::string& from, const std::string& to, const std::string& part) {
    SCOPED_TRACE(file + (" without " + from));
    ExpectFound(ReadAndNotNamed, Planted(Checkout(), file, from, to), file, part);
  };
  // A folder that is named in part, for one event only, or taken out again, and a form that nobody reads.
  for (const char* folder : {"cmake/", ".github/actions/"}) {
    const std::string all = std::string("      - \"") + folder + "**\"\n";
    const std::string part = std::string("leaves out a part of ") + folder;
    expect(kNarrow, all, "", part);
    expect(kNarrow, all, std::string("      - \"") + folder + "a.cmake\"\n", part);
    expect(kNarrow, all, all + "      - \"!" + folder + "a.cmake\"\n", "takes files out again");
    expect(kNarrow, "    paths: *paths\n", "    paths:\n      - \"src/**\"\n", part);
  }
  expect(kNarrow, "    paths: *paths\n", "    paths-ignore: [docs]\n", "a form that this rule cannot read");
  expect(kNarrow, "    paths: *paths\n", "    paths: *refs\n", "a form that this rule cannot read");
  expect(kNarrow, "    paths: *paths\n", "      paths: *paths\n", "a form that this rule cannot read");
  expect(kNarrow, "    paths: *paths\n", "    paths: ['src/**'] # 'cmake/**'\n", "leaves out a part of cmake/");
  expect(
    kNarrow, "      - \"cmake/**\"\n", "      - \"cmake/**\"\n      - \"!*/ScfaTools.cmake\"\n", "takes files out again"
  );
  ExpectFound(
    ReadAndNotNamed,
    Planted(
      Planted(Checkout(), kNarrow, "      - \".github/actions/**\"\n", ""),
      kNarrow,
      "uses: $/.github/actions/",
      "uses: \"$/.github/actions/"
    ),
    kNarrow,
    "leaves out a part of .github/actions/"
  );
  expect(
    kAndroid,
    "      - \"docs/reference/SWITCHES.md\"",
    "      - \"docs/x.md\"",
    "its filter leaves out docs/reference/SWITCHES.md"
  );
  // A star takes no folders below it, and one of these files is none of the other.
  expect(
    kAndroid,
    "      - \"docs/reference/SWITCHES.md\"",
    "      - \"docs/*/other.md\"",
    "its filter leaves out docs/reference/SWITCHES.md"
  );
  expect(kAndroid, "      - \"dependencies/**\"\n", "      - \"dependencies/*\"\n", "leaves out dependencies/patches");
  expect(
    kAndroid, "      - \"dependencies/**\"\n", "      - \"dependencies/patches/**\"\n", "leaves out dependencies/zlib"
  );
  // The last pattern that fits decides, and a list may stand in one line.
  constexpr const char* kMemory = ".github/workflows/asan.yml";
  expect(kMemory, "      - 'docs/reference/SWITCHES.md'\n", "", "its filter leaves out docs/reference/SWITCHES.md");
  expect(
    ".github/workflows/windows-commands.yml",
    "      - \"tests/CMakeLists.txt\"\n",
    "",
    "leaves out tests/CMakeLists.txt"
  );
  expect(
    ".github/workflows/build-settings.yml",
    "\"**/CMakeLists.txt\"",
    "\"*/CMakeLists.txt\"",
    "leaves out tests/setup/CMakeLists.txt"
  );
  expect(".github/workflows/net-compat.yml", "      - \"CMakePresets.json\"\n", "", "leaves out CMakePresets.json");
}

TEST(
  ActionsCacheRules,
  WhatATestReadsIsInItsFilter
)
{
  ExpectKept(ReadByATestAndNotNamed);
}

TEST(
  ActionsCacheRules,
  WhatATestReadsIsInItsFilter_FindsEach
)
{
  constexpr const char* kWindows = ".github/workflows/windows-commands.yml";
  constexpr const char* kGraphics = ".github/workflows/graphics-tests.yml";
  constexpr const char* kAhead = "src/scfa/gal/backends/d3d12/ShowAhead.h";
  constexpr const char* kTests = "tests/CMakeLists.txt";
  const std::string line = std::string("      - \"") + kAhead + "\"\n";
  const auto expect = [](const Texts& planted, const std::string& part) {
    SCOPED_TRACE(part);
    ExpectFound(ReadByATestAndNotNamed, planted, kWindows, part);
  };
  // Both programs with the header are named, and a file that none of them has is not asked for.
  expect(Planted(Checkout(), kWindows, line, ""), std::string("leaves out ") + kAhead + " of scfa_draw_thread_tests");
  for (const Breach& breach : ReadByATestAndNotNamed(Planted(Checkout(), kWindows, line, ""))) {
    EXPECT_TRUE(breach.what.contains(kAhead)) << breach.what;
  }
  // A file that is included by one that is included, one behind a variable, and one more source of a program.
  expect(
    Planted(Checkout(), kWindows, "      - \"src/platform/PlatformDefines.h\"\n", ""),
    "leaves out src/platform/PlatformDefines.h"
  );
  expect(
    Planted(Checkout(), kWindows, "      - \"src/moho/math/**\"\n", ""),
    "leaves out src/moho/math/GridPos.cpp of scfa_difffuzz"
  );
  expect(
    Planted(Checkout(), kWindows, "      - \"tools/replays/**\"", "      - \"x\""), "leaves out tools/replays/Zip.cpp"
  );
  expect(
    Planted(Checkout(), kTests, "render/BlockCoverTests.cpp", "render/BlockCoverTests.cpp render/LightLayerTests.cpp"),
    "leaves out tests/render/LightLayerTests.cpp of scfa_draw_thread_tests"
  );
  // A part of the engine, by its folder and by its name.
  ExpectFound(
    ReadByATestAndNotNamed,
    Planted(Checkout(), kGraphics, "      - \"src/scfa/gal/**\"\n", ""),
    kGraphics,
    "leaves out src/scfa/gal/D3DErrorToString.cpp of scfa_gal_tests"
  );
  ExpectFound(
    ReadByATestAndNotNamed,
    Planted(Checkout(), kGraphics, "      - \"src/scfa/view/ScreenSpaces.*\"\n", ""),
    kGraphics,
    "leaves out src/scfa/view/ScreenSpaces.cpp of scfa_gal_tests"
  );
  // What a test opens: by a path in its source, by one that the build gives it, and in each workflow that runs it.
  constexpr const char* kLinux = ".github/workflows/linux-client.yml";
  constexpr const char* kAsan = ".github/workflows/asan.yml";
  constexpr const char* kPanel = "tests/render/PerformanceReadingTests.cpp";
  const auto opens = [&](const char* workflow, const std::string& row, const std::string& part) {
    SCOPED_TRACE(row);
    const Texts planted = Planted(Checkout(), workflow, row, "x/");
    ExpectFound(ReadByATestAndNotNamed, planted, workflow, "leaves out " + part);
  };
  const std::string page = "docs/playing/PERFORMANCE_PANEL.md";
  opens(kLinux, page, page + ", which a test opens: " + kPanel);
  opens(kAsan, page, page + ", which a test opens: " + kPanel);
  opens(kLinux, "docs/playing/KEYBOARD.md", "docs/playing/KEYBOARD.md, which a test opens: tests/lua/");
  opens(kLinux, "tools/release/linux/package.sh", "tools/release/linux/package.sh");
  opens(kLinux, "data/scfa/effects/water_hd.fx", "data/scfa/effects/water_hd.fx");
  opens(kLinux, "data/scfa/simspeed/", "data/scfa/simspeed/**, which a test opens: cmake/ScfaPosix.cmake");
  const auto reads = [&](const std::string& from, const std::string& to, const std::string& part) {
    SCOPED_TRACE(to);
    Texts planted = Checkout();
    Read(planted, kPanel);
    ExpectFound(ReadByATestAndNotNamed, Planted(planted, kPanel, from, to), kPanel, part);
  };
  reads("PERFORMANCE_PANEL.md\"", "PANEL.md\"", "opens docs/playing/PANEL.md, which is not there");
  reads("SCFA_SOURCE_DIR \"/docs/playing/PERFORMANCE_PANEL.md\"", "Page(SCFA_SOURCE_DIR)", "without a path behind it");
  // What it can no longer read is no silent success.
  expect(
    Planted(Checkout(), kTests, "add_executable(scfa_draw_thread_tests", "add_library(scfa_draw_thread_tests"),
    "no longer finds the sources of scfa_draw_thread_tests"
  );
}
