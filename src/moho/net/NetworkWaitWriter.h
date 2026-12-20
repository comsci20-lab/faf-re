// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include "NetworkWaitTracker.h"

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <exception>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

namespace moho
{
  struct NetworkWaitGame
  {
    std::string id, started;
    std::string names[NetworkWaitTracker::kMaxPeers];
    std::int32_t ownerIds[NetworkWaitTracker::kMaxPeers]{};
  };

  // Owned values only. A write can outlive the session and all its clients.
  struct NetworkWaitRow
  {
    NetworkWaitGame game;
    NetworkWaitTracker::GameTotals totals;
    std::string updated;
    bool ended = false;
  };

  void WriteNetworkWaitCsv(const std::string& path, const NetworkWaitRow& snapshot);

  class NetworkWaitWriter
  {
  public:
    static constexpr std::size_t kMaxPending = 8;

    explicit NetworkWaitWriter(
      std::function<void(const NetworkWaitRow&)> write
    )
      : mWrite(std::move(write))
      , mWorker([this] {
        Run();
      })
    {}

    ~NetworkWaitWriter()
    {
      {
        std::scoped_lock lock(mMutex);
        mStopping = true;
      }
      mChanged.notify_all();
      mWorker.join();
    }

    // Periodic updates never wait for space. Only session teardown, outside the
    // client and diagnostics locks, can wait if more than eight games back up.
    void Queue(
      NetworkWaitRow row
    )
    {
      std::unique_lock lock(mMutex);
      for (auto& pending : mPending) {
        if (pending.game.id == row.game.id) {
          if (!pending.ended) {
            pending = std::move(row);
          }
          return;
        }
      }
      if (!row.ended && mPending.size() >= kMaxPending) {
        return;
      }
      mChanged.wait(lock, [this] {
        return mPending.size() < kMaxPending;
      });
      mPending.push_back(std::move(row));
      mChanged.notify_all();
    }

  private:
    void Run()
    {
      for (;;) {
        std::unique_lock lock(mMutex);
        mChanged.wait(lock, [this] {
          return mStopping || !mPending.empty();
        });
        if (mPending.empty()) {
          return;
        }
        auto row = std::move(mPending.front());
        mPending.pop_front();
        lock.unlock();
        mChanged.notify_all();
        try {
          mWrite(row);
        } catch (const std::exception&) {
          // A failed diagnostic write must not terminate the game or discard later rows.
        }
      }
    }

    std::function<void(const NetworkWaitRow&)> mWrite;
    std::mutex mMutex;
    std::condition_variable mChanged;
    std::deque<NetworkWaitRow> mPending;
    bool mStopping = false;
    std::thread mWorker;
  };
} // namespace moho
