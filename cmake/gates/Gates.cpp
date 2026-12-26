// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

/* The checks of a build that read many files: one process for all of them, on all processors. cmake/ScfaGates.cmake
 * builds it for the machine that builds, and starts it only when a file that it reads has changed.
 *
 *   scfa_gates math-calls   <name>=<value>...   MathCalls.h
 *   scfa_gates x87-includes <name>=<value>...   X87Includes.h
 *
 * Ends with 0 when nothing is refused. */

#include "MathCalls.h"
#include "X87Includes.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace
{
  using scfa::gates::Failure;
  using scfa::gates::Words;

  class HostSystem final : public scfa::gates::System
  {
  public:
    std::optional<std::string> Load(const std::string& path) override
    {
      std::ifstream file(path, std::ios::binary | std::ios::ate);
      if (!file) {
        return std::nullopt;
      }
      const std::streamoff size = file.tellg();
      if (size < 0) {
        return std::nullopt;
      }
      std::string bytes(static_cast<std::size_t>(size), '\0');
      file.seekg(0);
      if (!file.read(bytes.data(), static_cast<std::streamsize>(bytes.size()))) {
        return std::nullopt;
      }
      return bytes;
    }

    void Replace(const std::string& path, const std::string& bytes) override
    {
      const std::string own = Beside(path);
      std::ofstream file(own, std::ios::binary);
      file << bytes;
      file.close();
      std::error_code error;
      if (file) {
        std::filesystem::rename(own, path, error);
      }
      if (!file || error) {
        Remove(own);
        throw Failure(std::format("{} cannot be written", path));
      }
    }

    void Remove(const std::string& path) override
    {
      std::error_code error;
      std::filesystem::remove(path, error);
      if (error) {
        throw Failure(std::format("{} cannot be deleted: {}", path, error.message()));
      }
    }

    std::string StateOf(const std::string& path) override
    {
      std::error_code error;
      // Where the links end: package managers give each version a folder of its own, but not a time of its own.
      const std::filesystem::path real = std::filesystem::canonical(path, error);
      if (error) {
        throw Failure(std::format("there is no {}", path));
      }
      const auto size = std::filesystem::file_size(real, error);
      if (error) {
        throw Failure(std::format("{} is no file", path));
      }
      const auto time = std::filesystem::last_write_time(real, error).time_since_epoch().count();
      if (error) {
        throw Failure(std::format("{} has no time", path));
      }
      return std::format("{} {} {} {}", path, real.string(), size, time);
    }

    std::string Run(const Words& command) override
    {
      std::string line;
      for (const std::string& word : command) {
        line += Quoted(word) + ' ';
      }
#ifdef _WIN32
      std::FILE* const pipe = _popen(("\"" + line + "\"").c_str(), "rb"); // cmd takes the outer quotes away
#else
      std::FILE* const pipe = popen(line.c_str(), "r");
#endif
      if (pipe == nullptr) {
        throw Failure(std::format("{} did not start", command.front()));
      }
      std::string text;
      std::array<char, 1 << 16> part{};
      while (const std::size_t count = std::fread(part.data(), 1, part.size(), pipe)) {
        text.append(part.data(), count);
      }
      const bool torn = std::ferror(pipe) != 0;
#ifdef _WIN32
      const int status = _pclose(pipe);
#else
      const int ended = pclose(pipe);
      const int status = WIFEXITED(ended) ? WEXITSTATUS(ended) : 128;
#endif
      if (status != 0 || torn) {
        throw Failure(std::format("this command ended with {}: {}", status, line));
      }
      return text;
    }

    std::string Beside(const std::string& path) override
    {
#ifdef _WIN32
      return std::format("{}.{}.tmp", path, _getpid());
#else
      return std::format("{}.{}.tmp", path, getpid());
#endif
    }

    void ForEach(std::size_t count, const std::function<void(std::size_t)>& work) override
    {
      std::atomic<std::size_t> next = 0;
      std::mutex failed;
      std::exception_ptr failure;
      const auto take = [&] {
        for (std::size_t at = next++; at < count; at = next++) {
          try {
            work(at);
          } catch (...) {
            const std::scoped_lock lock(failed);
            if (!failure) {
              failure = std::current_exception();
            }
            next = count;
          }
        }
      };
      std::vector<std::thread> threads;
      const std::size_t most = std::min<std::size_t>(count, std::thread::hardware_concurrency());
      threads.reserve(most);
      for (std::size_t more = 1; more < most; ++more) {
        try {
          threads.emplace_back(take);
        } catch (const std::system_error&) {
          break; // the host gives no more: those that run do the work
        }
      }
      take();
      for (std::thread& thread : threads) {
        thread.join();
      }
      if (failure) {
        std::rethrow_exception(failure);
      }
    }

  private:
    static std::string Quoted(const std::string& word)
    {
#ifdef _WIN32
      return "\"" + word + "\"";
#else
      std::string quoted = "'";
      for (const char letter : word) {
        quoted += letter == '\'' ? std::string("'\\''") : std::string(1, letter);
      }
      return quoted + "'";
#endif
    }
  };

  /** The words <name>=<value> of the command. */
  class Options
  {
  public:
    Options(int count, char** words)
    {
      for (const std::string& word : std::vector<std::string>(words, words + count)) {
        const std::size_t at = word.find('=');
        if (at == std::string::npos) {
          throw Failure(std::format("'{}' is no <name>=<value>", word));
        }
        values_[word.substr(0, at)] = word.substr(at + 1);
      }
    }

    [[nodiscard]] std::string Get(const std::string& name) const
    {
      const auto found = values_.find(name);
      if (found == values_.end() || found->second.empty()) {
        throw Failure(std::format("it needs {}=<value>", name));
      }
      return found->second;
    }

    [[nodiscard]] std::string GetOr(const std::string& name, const std::string& other) const
    {
      const auto found = values_.find(name);
      return found == values_.end() ? other : found->second;
    }

  private:
    std::map<std::string, std::string> values_;
  };

  /** Looks, prints, and says whether nothing is refused. */
  bool Passes(scfa::gates::System& system, const std::string& check, const std::string& program, const Options& options)
  {
    Words refused;
    std::string passed;
    std::string title;
    if (check == "math-calls") {
      const scfa::gates::math::Question question{
        .program = program,
        .nm = options.Get("nm"),
        .objdump = options.Get("objdump"),
        .compiler = options.Get("compiler"),
        .target = options.GetOr("target", ""),
        .allowed = options.Get("allowed"),
        .planted = options.Get("planted"),
        .objects = scfa::gates::ListIn(system, options.Get("objects")),
        .facts = options.Get("facts"),
      };
      scfa::gates::math::Answer answer = scfa::gates::math::Check(system, question);
      refused = std::move(answer.refused);
      passed = std::format(
        "{} objects and the planted one, {} of them looked at: no unreviewed call of the system's math",
        question.objects.size(), answer.looked
      );
      title = std::format("calls of the system's math that {} does not name", question.allowed);
    } else if (check == "x87-includes") {
      const Words files = scfa::gates::ListIn(system, options.Get("files"));
      refused = scfa::gates::x87::Check(system, options.Get("root"), files);
      passed = std::format("{} sources include the software x87 as they should", files.size());
      title = "the layers of the software x87 (docs/development/X87_MATH.md, Compiler settings)";
    } else {
      throw Failure("there is no such check");
    }
    if (refused.empty()) {
      std::cout << check << ": " << passed << '\n';
      return true;
    }
    std::cout << check << ": " << title << ":\n";
    for (const std::string& line : refused) {
      std::cout << "  " << line << '\n';
    }
    return false;
  }
} // namespace

int main(int count, char** words)
{
  const std::string check = count > 1 ? words[1] : "";
  try {
    HostSystem system;
    const Options options(std::max(count - 2, 0), words + std::min(count, 2));
    return Passes(system, check, words[0], options) ? 0 : 1;
  } catch (const std::exception& error) {
    std::cout << check << ": " << error.what() << '\n';
    return 1;
  }
}
