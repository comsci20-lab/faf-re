// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

/**
 * Engine addition (in-game launcher plan, WP2): running a helper program and reading what it prints, one interface
 * with one implementation per platform. The lobby client runs FAF's faf-uid with it.
 *
 * - Windows (src/platform/windows/ProcessWindows.cpp): CreateProcessW with no window, both outputs through pipes.
 * - POSIX (src/platform/posix/ProcessPosix.cpp): posix_spawn with both outputs through pipes.
 *
 * OpenInBrowser hands a web page to the system's browser: the FAF sign-in page. CurrentProgram, CurrentArgs and Start
 * let the game start itself again, on another featured mod's files.
 */

#include <chrono>
#include <expected>
#include <memory>
#include <string>
#include <vector>

namespace platform::process
{
  struct Output
  {
    int exitCode = -1;
    std::string out;
    std::string err;
  };

  /**
   * Runs `program` with `args` (each one argument, quoted as needed), with no window, and waits for it to end. A
   * program still running after `timeout` is stopped, and that is an error, as is one that can't start.
   */
  [[nodiscard]] std::expected<Output, std::string>
  Run(const std::string& program, const std::vector<std::string>& args, std::chrono::milliseconds timeout);

  /**
   * Opens `url` (http or https only; anything else is refused) in the system's browser and returns once the system
   * took it or refused it. Windows: the shell, with COM set up on the calling thread for the call, as the shell's
   * handlers need, or on an account with no default browser the command a browser registered for https links; run it
   * off the game's thread, as it can take a moment. Linux: xdg-open from PATH; macOS: /usr/bin/open. An opener still
   * running after a few seconds runs the browser itself: it took the page, and it is left running.
   */
  [[nodiscard]] std::expected<void, std::string> OpenInBrowser(const std::string& url);

  /** The running program's process id: the updater's setup waits for it to end before it swaps the files. */
  [[nodiscard]] unsigned long CurrentProcessId();

  /** The running program's own file, as a full path. */
  [[nodiscard]] std::expected<std::string, std::string> CurrentProgram();

  /**
   * The running program's arguments as it was started with them, without the program itself. Windows: the process's
   * own command line read as CommandLineToArgvW reads it (UTF-8 here); Linux: /proc/self/cmdline; macOS: the C
   * runtime's argv.
   */
  [[nodiscard]] std::vector<std::string> CurrentArgs();

  /** One program above the running one: the program that started it, or one further up. */
  struct Ancestor
  {
    std::string program; ///< its file, a full path where the system gives one, else its name
    std::string product; ///< Windows: the product name in its version resource; empty elsewhere or without one
  };

  /**
   * The programs above the running one, its parent first, at most `depth` of them. The list ends early at a program
   * that has ended or that the system doesn't let this one look at. Windows: the process list, each parent checked to
   * have started before its child (a parent's id can belong to a newer process once the parent has ended); under Wine
   * the Unix processes above Wine's follow, read from /proc through the Z: drive. Linux: /proc. macOS: the kernel's
   * process table.
   */
  [[nodiscard]] std::vector<Ancestor> Ancestors(int depth);

  /**
   * Starts `program` with `args` (each one argument, quoted as needed) and doesn't wait for it: it runs on after this
   * program ends. Same working folder and environment; no handle or pipe is passed on.
   */
  [[nodiscard]] std::expected<void, std::string>
  Start(const std::string& program, const std::vector<std::string>& args);

  /**
   * Engine addition (docs/CLIENT_SERVER.md "The master server"): a program this one runs beside itself and ends with
   * itself: the server of a game the player hosts. Its output goes to `logFile`; it ends when `Stop` is called or the
   * `Child` goes, and when this program ends at all (Windows: a job object that closes with the process; POSIX: the
   * child asks the kernel for SIGTERM when its parent dies, Linux only, and `Stop` sends it).
   */
  class Child
  {
  public:
    /** Starts `program` with `args` in `workingFolder`, its output (both streams) to `logFile`. */
    [[nodiscard]] static std::expected<std::unique_ptr<Child>, std::string> Spawn(
      const std::string& program,
      const std::vector<std::string>& args,
      const std::string& workingFolder,
      const std::string& logFile
    );
    ~Child();
    Child(const Child&) = delete;
    Child& operator=(const Child&) = delete;

    /** Still running; false once it ended (then `ExitCode` holds its code). */
    [[nodiscard]] bool Running();
    [[nodiscard]] int ExitCode() const noexcept
    {
      return mExitCode;
    }
    /** Asks it to end (Windows: ends it; POSIX: SIGTERM) and waits up to `wait` for it, then ends it outright. */
    void Stop(std::chrono::milliseconds wait);

  private:
    Child() = default;
    struct SNative;
    std::unique_ptr<SNative> mNative;
    int mExitCode = -1;
  };
} // namespace platform::process
