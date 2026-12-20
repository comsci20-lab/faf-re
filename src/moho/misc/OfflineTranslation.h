#pragma once

#include <cstdint>
#include <deque>
#include <optional>
#include <string>

namespace moho
{
  // The caller holds the translator mutex. Times are monotonic milliseconds.
  class OfflineTranslationQueue
  {
  public:
    struct Request
    {
      unsigned id;
      std::string text;
      std::uint64_t expires;
    };

    unsigned Push(std::string text, std::uint64_t now);
    std::optional<Request> Pop(std::uint64_t now);
    bool Empty() const
    {
      return mRequests.empty();
    }

  private:
    void DiscardExpired(std::uint64_t now);
    std::deque<Request> mRequests;
    unsigned mNextId = 0;
  };

  void RegisterOfflineTranslation();
} // namespace moho
