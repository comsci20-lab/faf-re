// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Added in our engine implementation (in-game launcher plan, WP4): the live replay relay
// (src/online/ReplayRelay.h).

#include "online/ReplayRelay.h"

#include <algorithm>

#include "online/Json.h"

namespace scfa::online
{
  namespace
  {
    constexpr std::size_t kChunk = 16384;
    /** How long the end of a game keeps trying to get its last bytes out (the Rust client's UPLOAD_FLUSH_TIMEOUT). */
    constexpr auto kFlushTime = std::chrono::seconds(60);
    constexpr auto kFirstBackoff = std::chrono::seconds(2);
    constexpr auto kMaxBackoff = std::chrono::seconds(30);

    /** Each upload or live viewer needs its own single-use address. Never log the returned URL. */
    std::expected<std::string, std::string> ReplayAddress(
      const ReplayRelaySettings& settings,
      const ReplayRelay::TokenSource& tokens
    )
    {
      const auto token = tokens ? tokens() : std::expected<std::string, std::string>();
      if (!token) {
        return std::unexpected("Sign in to FAF to access the replay service (" + token.error() + ").");
      }
      if (token->empty() && settings.webSocketUrl.empty()) {
        return std::unexpected("Sign in to FAF to access the replay service.");
      }
      if (!settings.webSocketUrl.empty()) {
        return settings.webSocketUrl;
      }
      platform::http::Call call;
      call.url = settings.userServiceUrl + "/replay/access";
      call.headers = "Accept: application/json\r\nAuthorization: Bearer " + *token + "\r\n";
      call.userAgent = settings.userAgent;
      long status = 0;
      std::string body;
      if (const auto sent = platform::http::Request(call, status, body); !sent) {
        return std::unexpected("FAF's replay service could not be reached: " + sent.error());
      }
      const auto answer = ParseJson(body);
      if (status != 200 || !answer || answer->String("accessUrl").empty()) {
        return std::unexpected("The FAF user service answered " + std::to_string(status) + " without a replay link.");
      }
      return answer->String("accessUrl");
    }
  } // namespace

  ReplayRelay::ReplayRelay(
    ReplayRelaySettings settings
  )
    : mSettings(std::move(settings))
  {
    (void)link::SocketsInit();
  }

  ReplayRelay::~ReplayRelay()
  {
    Stop();
  }

  void ReplayRelay::SetLog(
    std::function<void(const char*)> log
  )
  {
    mLog = std::move(log);
  }

  void ReplayRelay::Log(
    const std::string& line
  ) const
  {
    if (mLog) {
      mLog(("replay relay: " + line).c_str());
    }
  }

  std::expected<std::uint16_t, std::string> ReplayRelay::Listen()
  {
    if (mListener == link::kInvalidSocket) {
      mListener = link::ListenTcp("127.0.0.1", 0);
      if (mListener == link::kInvalidSocket) {
        return std::unexpected(
          "no replay listener on 127.0.0.1 (error " + std::to_string(link::LastSocketError()) + ")"
        );
      }
    }
    return link::LocalPort(mListener);
  }

  void ReplayRelay::Start(
    TokenSource tokens
  )
  {
    mTokens = std::move(tokens);
    mStop = false;
    mThread = std::thread([this] {
      Run();
    });
  }

  bool ReplayRelay::Finish(
    const std::chrono::milliseconds limit
  )
  {
    std::unique_lock<std::mutex> lock(mDoneLock);
    mDoneSignal.wait_for(lock, limit, [this] {
      return mDone;
    });
    return mDone && mAllSent;
  }

  void ReplayRelay::Stop()
  {
    mStop = true;
    {
      std::lock_guard<std::mutex> lock(mDoneLock);
      link::CloseSocket(mListener); // ends a waiting accept
      link::CloseSocket(mGame);     // ends a waiting recv
    }
    mSocket.Close();
    if (mThread.joinable()) {
      mThread.join();
    }
  }

  void ReplayRelay::Failed(
    const std::string& why
  )
  {
    if (why != mLastFailure) {
      Log(why);
      mLastFailure = why;
    }
    mBackoff = mBackoff.count() == 0 ? kFirstBackoff : std::min<std::chrono::seconds>(kMaxBackoff, mBackoff * 2);
    mNextTry = std::chrono::steady_clock::now() + mBackoff;
  }

  bool ReplayRelay::Forward()
  {
    if (!mConnected) {
      if (std::chrono::steady_clock::now() < mNextTry) {
        return false; // a failure a moment ago: the bytes wait for the next try
      }
      const auto url = ReplayAddress(mSettings, mTokens);
      if (!url) {
        Failed(url.error());
        return false;
      }
      if (!mSocket.Open(*url, {}, mSettings.userAgent)) {
        Failed("could not connect to the replay service");
        return false;
      }
      mConnected = true;
      mSentHere = 0; // a new connection gets the stream from its start
      mBackoff = std::chrono::seconds(0);
      mLastFailure.clear();
      Log("sending the replay");
    }
    while (mSentHere < mStream.size()) {
      const std::size_t size = std::min(kChunk, mStream.size() - mSentHere);
      if (const auto sent = mSocket.SendBinary(std::string_view(mStream).substr(mSentHere, size)); !sent) {
        mSocket.Close();
        mConnected = false;
        Failed("the replay service dropped: " + sent.error());
        return false;
      }
      mSentHere += size;
      mSent = std::max<std::uint64_t>(mSent.load(), mSentHere);
    }
    return true;
  }

  void ReplayRelay::Run()
  {
    // In slices, so Stop is seen on every system (link::WaitReadable).
    int ready = 0;
    while (!mStop.load() && (ready = link::WaitReadable(mListener, 200)) == 0) {}
    const link::SocketHandle game =
      mStop.load() || ready < 0 ? link::kInvalidSocket : ::accept(mListener, nullptr, nullptr);
    link::NoSigPipe(game);
    if (game == link::kInvalidSocket) {
      std::lock_guard<std::mutex> lock(mDoneLock);
      mDone = true;
      mDoneSignal.notify_all();
      return;
    }
    {
      std::lock_guard<std::mutex> lock(mDoneLock);
      mGame = game;
    }
    char buffer[65536];
    for (;;) {
      const int waited = link::WaitReadable(game, 200);
      if (waited == 0 && !mStop.load()) {
        continue;
      }
      const int got = waited < 0 || mStop.load() ? -1 : static_cast<int>(::recv(game, buffer, sizeof(buffer), 0));
      if (got <= 0 || mStop.load()) {
        break;
      }
      if (mStream.size() + static_cast<std::size_t>(got) > mSettings.maxBytes) {
        Log("the replay grew past its limit; the rest isn't sent");
        break;
      }
      mStream.append(buffer, static_cast<std::size_t>(got));
      mFromGame = mStream.size();
      (void)Forward(); // a failure is retried with the next bytes, from the start
    }
    // The game's stream ended: the last bytes tell the service the game is over, so keep trying for a while.
    bool allSent = false;
    const auto until = std::chrono::steady_clock::now() + kFlushTime;
    while (!mStop.load() && !(allSent = Forward()) && std::chrono::steady_clock::now() < until) {
      for (int i = 0; i < 20 && !mStop.load(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
      }
    }
    mSocket.Close();
    {
      std::lock_guard<std::mutex> lock(mDoneLock);
      link::CloseSocket(mGame);
    }
    Log(
      std::string(allSent ? "sent " : "gave up after ") + std::to_string(mSent.load()) + " of " +
      std::to_string(mStream.size()) + " bytes"
    );
    std::lock_guard<std::mutex> lock(mDoneLock);
    mDone = true;
    mAllSent = allSent;
    mDoneSignal.notify_all();
  }

  LiveReplayViewer::LiveReplayViewer(
    ReplayRelaySettings settings
  )
    : mSettings(std::move(settings))
  {
    (void)link::SocketsInit();
  }

  LiveReplayViewer::~LiveReplayViewer()
  {
    Stop();
  }

  void LiveReplayViewer::Start(
    ReplayRelay::TokenSource tokens,
    std::string uid,
    std::string viewer
  )
  {
    Stop();
    if (
      uid.empty() || uid.size() > 20 || uid.find_first_not_of("0123456789") != std::string::npos || viewer.empty() ||
      viewer.size() > 64 ||
      viewer.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.") != std::string::npos
    ) {
      std::lock_guard lock(mLock);
      mResult = std::unexpected("Invalid FAF game number or player name.");
      return;
    }
    mStop = false;
    mThread = std::thread([this, tokens = std::move(tokens), path = "/" + uid + "/" + viewer + ".scfareplay"] {
      Run(tokens, path);
      mSocket.Close();
    });
  }

  std::expected<std::string, std::string> LiveReplayViewer::Poll()
  {
    std::lock_guard lock(mLock);
    return mResult;
  }

  void LiveReplayViewer::Stop()
  {
    mStop = true;
    mSocket.Close(); // ends a blocked Receive
    if (mThread.joinable()) {
      mThread.join();
    }
    std::lock_guard lock(mLock);
    mResult = std::string{};
  }

  void LiveReplayViewer::Run(
    const ReplayRelay::TokenSource& tokens,
    const std::string& path
  )
  {
    using namespace std::chrono_literals;
    using Clock = std::chrono::steady_clock;
    const auto fail = [this](const std::string& why) {
      std::lock_guard lock(mLock);
      mResult = std::unexpected(why);
    };
    const auto url = ReplayAddress(mSettings, tokens);
    if (!url) {
      return fail(url.error());
    }
    const std::string request = "G" + path + '\0';
    if (mStop || !mSocket.Open(*url, {}, mSettings.userAgent) || mStop || !mSocket.SendBinary(request)) {
      return fail("Could not connect to the live replay service.");
    }
    // A delayed or unavailable replay must not leave the launcher for a blocking read in the engine.
    std::string bytes;
    enum class Got
    {
      Data,
      Text,
      Ended
    };
    const auto receive = [&] {
      bool binary = false;
      const auto got = mSocket.Receive(bytes, &binary);
      if (!got || *got != platform::http::WebSocket::Received::Message) {
        return Got::Ended;
      }
      return binary ? Got::Data : Got::Text;
    };
    // Before any replay data a text message is the service's refusal; once streaming, one is skipped.
    while (!mStop && bytes.empty()) {
      if (receive() != Got::Data) {
        return fail("FAF has no live replay available for this game yet.");
      }
    }
    if (mStop) {
      return;
    }
    link::SocketHandle listener = link::ListenTcp("127.0.0.1", 0);
    if (listener == link::kInvalidSocket) {
      return fail("Could not open the local replay connection.");
    }
    link::SetNonBlocking(listener);
    {
      std::lock_guard lock(mLock);
      mResult = "gpgnet://127.0.0.1:" + std::to_string(link::LocalPort(listener)) + path;
    }
    // Only the expected engine opening gets this stream. Discard other connections and partial requests.
    link::SocketHandle game = link::kInvalidSocket;
    const auto until = Clock::now() + mSettings.liveOpenWait;
    while (!mStop && Clock::now() < until) {
      const int ready = link::WaitReadable(listener, 100);
      if (ready < 0) {
        break;
      }
      if (!ready || (game = ::accept(listener, nullptr, nullptr)) == link::kInvalidSocket) {
        continue;
      }
      link::SetNonBlocking(game);
      link::NoSigPipe(game);
      std::string opening(request.size(), '\0');
      std::size_t offset = 0;
      const auto limit = std::min(until, Clock::now() + 3s);
      while (!mStop && offset < opening.size() && Clock::now() < limit) {
        const int readable = link::WaitReadable(game, 100);
        if (readable == 0) {
          continue;
        }
        const int n = readable < 0
          ? -1
          : static_cast<int>(::recv(game, opening.data() + offset, static_cast<int>(opening.size() - offset), 0));
        if (n <= 0) {
          break;
        }
        offset += static_cast<std::size_t>(n);
      }
      if (offset == opening.size() && opening == request) {
        break;
      }
      link::CloseSocket(game);
    }
    link::CloseSocket(listener);
    if (game == link::kInvalidSocket) {
      return fail("The game did not open the live replay in time.");
    }
    // Let the TCP connection apply back pressure. Keep only one WebSocket message and stay cancellable when paused.
    while (!mStop) {
      std::size_t sent = 0;
      while (!mStop && sent < bytes.size()) {
        const int n = static_cast<int>(
          ::send(game, bytes.data() + sent, static_cast<int>(std::min(kChunk, bytes.size() - sent)), link::kSendFlags)
        );
        if (n > 0) {
          sent += static_cast<std::size_t>(n);
        } else if (n < 0 && link::WouldBlock(link::LastSocketError())) {
          std::this_thread::sleep_for(20ms);
        } else {
          link::CloseSocket(game);
          return;
        }
      }
      Got got = receive();
      while (!mStop && got == Got::Text) {
        got = receive();
      }
      if (mStop || got != Got::Data) {
        break;
      }
    }
    link::CloseSocket(game);
  }
} // namespace scfa::online
