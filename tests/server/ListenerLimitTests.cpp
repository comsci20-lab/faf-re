// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// The server's TCP listeners on the loopback address: the REST API's header limit (server/RestListener.h) and the
// observer requests that wait for the organiser (server/ObserverListener.h, plan WP17.9).
#include <gtest/gtest.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "remote/net/UdpSocket.h"
#include "server/ControlListener.h"
#include "server/ObserverListener.h"
#include "server/ReplayLog.h"
#include "server/RestListener.h"

namespace
{
  constexpr const char* kToken = "listener-test-admin-token";

  std::uint64_t NowUs()
  {
    return static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()
    );
  }

  /** A loopback endpoint `open` accepts, from a few fixed ports (the listeners don't report a port of the system's). */
  template <typename Open>
  int OpenOnSomePort(
    const int first,
    Open&& open
  )
  {
    for (int port = first; port < first + 20; ++port) {
      scfa::remote::net::SEndpoint at{};
      if (scfa::remote::net::ParseEndpoint("127.0.0.1:" + std::to_string(port), at) && open(at)) {
        return port;
      }
    }
    return -1;
  }

  int Connect(
    const int port
  )
  {
    const int s = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<std::uint16_t>(port));
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (s < 0 || ::connect(s, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
      if (s >= 0) {
        ::close(s);
      }
      return -1;
    }
    timeval wait{0, 50'000};
    (void)::setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof(wait));
    return s;
  }

  void SendAll(
    const int s,
    const std::string& text
  )
  {
    std::size_t sent = 0;
    while (sent < text.size()) {
      const ssize_t n = ::send(s, text.data() + sent, text.size() - sent, MSG_NOSIGNAL);
      if (n <= 0) {
        return;
      }
      sent += static_cast<std::size_t>(n);
    }
  }

  /** Polls the REST listener until the client has an answer (or 3 s pass); the answer and the requests handed out. */
  std::string Exchange(
    scfa::server::CRestListener& rest,
    const int client,
    std::vector<scfa::server::SControlRequest>& requests
  )
  {
    std::string answer;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (std::chrono::steady_clock::now() < deadline) {
      rest.Poll(requests, NowUs());
      if (!requests.empty()) {
        break;
      }
      char buffer[4096];
      const ssize_t got = ::recv(client, buffer, sizeof(buffer), 0);
      if (got > 0) {
        answer.append(buffer, static_cast<std::size_t>(got));
      } else if (got == 0) {
        break;
      }
    }
    return answer;
  }

  /** Waits up to 3 s for `done`. */
  bool Within3s(
    const std::function<bool()>& done
  )
  {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (std::chrono::steady_clock::now() < deadline) {
      if (done()) {
        return true;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return done();
  }
} // namespace

TEST(
  RestListener,
  RefusesHeadersPastTheLimitAlsoWhenTheyComeWhole
)
{
  scfa::server::CRestListener rest;
  const int port = OpenOnSomePort(27390, [&rest](const scfa::remote::net::SEndpoint& at) {
    return rest.Open(at, kToken, "").has_value();
  });
  ASSERT_GT(port, 0);
  const std::string auth = std::string("Authorization: Bearer ") + kToken + "\r\n";

  // 9 KB of headers with their blank line, sent at once: refused, not handed out as a request.
  const int big = Connect(port);
  ASSERT_GE(big, 0);
  SendAll(big, "GET /api/v1/status HTTP/1.1\r\nHost: x\r\n" + auth + "X-Pad: " + std::string(9000, 'a') + "\r\n\r\n");
  std::vector<scfa::server::SControlRequest> requests;
  const std::string answer = Exchange(rest, big, requests);
  ::close(big);
  EXPECT_TRUE(requests.empty());
  EXPECT_NE(answer.find(" 413 "), std::string::npos) << answer;
  EXPECT_NE(answer.find("headers too large"), std::string::npos) << answer;

  // A request under the limit still becomes the status op.
  const int small = Connect(port);
  ASSERT_GE(small, 0);
  SendAll(small, "GET /api/v1/status HTTP/1.1\r\nHost: x\r\n" + auth + "X-Pad: " + std::string(6000, 'a') + "\r\n\r\n");
  requests.clear();
  (void)Exchange(rest, small, requests);
  ::close(small);
  ASSERT_EQ(requests.size(), 1u);
  EXPECT_EQ(requests[0].op, "status");
}

TEST(
  ObserverListener,
  WaitingListsTheHeldRequestsUntilAnsweredOrGone
)
{
  auto log = std::make_shared<scfa::server::CReplayLog>();
  scfa::server::CObserverListener observers(log, &NowUs, 0.0);
  observers.HoldUnknownTokens();
  const int port = OpenOnSomePort(27410, [&observers](const scfa::remote::net::SEndpoint& at) {
    return observers.Start(at).has_value();
  });
  ASSERT_GT(port, 0);
  const auto waitingTokens = [&observers] {
    std::vector<std::string> tokens;
    for (const scfa::server::CObserverListener::SRequest& asked : observers.Waiting()) {
      tokens.push_back(asked.token);
    }
    return tokens;
  };

  const int first = Connect(port);
  const int second = Connect(port);
  const int third = Connect(port);
  ASSERT_GE(first, 0);
  ASSERT_GE(second, 0);
  ASSERT_GE(third, 0);
  SendAll(first, std::string("G/asks-1") + '\0');
  ASSERT_TRUE(Within3s([&] {
    return waitingTokens().size() == 1u;
  }));
  SendAll(second, std::string("G/asks-2") + '\0');
  SendAll(third, std::string("G/asks-3") + '\0');
  ASSERT_TRUE(Within3s([&] {
    return waitingTokens().size() == 3u;
  }));
  EXPECT_EQ(waitingTokens().front(), "asks-1"); // oldest first
  EXPECT_EQ(observers.TakeRequests().size(), 3u);
  EXPECT_EQ(observers.Waiting().size(), 3u); // reporting them doesn't answer them
  for (const scfa::server::CObserverListener::SRequest& asked : observers.Waiting()) {
    EXPECT_FALSE(asked.from.empty());
  }

  observers.AllowToken("asks-1");
  observers.RefuseToken("asks-2");
  EXPECT_TRUE(Within3s([&] {
    return waitingTokens() == std::vector<std::string>{"asks-3"};
  }));
  ::close(third); // left while waiting
  EXPECT_TRUE(Within3s([&] {
    return observers.Waiting().empty();
  }));
  ::close(first);
  ::close(second);
  observers.Stop();
}
