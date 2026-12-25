// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <thread>
#include <utility>

namespace fa
{
  /**
   * It keeps boost's rule for a thread object destroyed while its thread still runs: the thread goes on, detached.
   * `std::thread` would end the program there instead, and the engine deletes running threads on purpose
   * (`CLauncherLink`, `CReplayClient`, `WldSessionInfo` replace their worker, `CNetUDPConnector` starts one it
   * never joins). Like boost's, an exception that leaves the thread function ends the program.
   */
  class thread
  {
  public:
    template <class F>
    explicit thread(
      F&& function
    )
      : mThread(std::forward<F>(function))
    {}

    /**
     * boost closes the thread handle when the object is still joinable: the thread runs on,
     * detached. std::thread::detach does the same.
     */
    ~thread()
    {
      if (mThread.joinable()) {
        mThread.detach();
      }
    }

    thread(const thread&) = delete;
    thread& operator=(const thread&) = delete;

    /**
     * Waits for the thread to finish. boost's never throws: it waits on the handle with no timeout, closes it and
     * clears the joinable byte.
     */
    void join() noexcept
    {
      if (!mThread.joinable()) {
        return;
      }
      if (mThread.get_id() == std::this_thread::get_id()) {
        mThread.detach();
        return;
      }
      mThread.join();
    }

  private:
    std::thread mThread;
  };
} // namespace fa
