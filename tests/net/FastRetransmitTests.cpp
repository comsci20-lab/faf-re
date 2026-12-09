// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// net_FastRetransmit (issue #237): how long a lost DATA packet keeps the
// receiver waiting, with the switch off and on.
//
// Two real CNetUDPConnectors in this process, joined by peer transports
// (NetPeerTransport.h) that drop the first send of one DATA packet and pass
// everything else, the resend of that packet included. One side sends a stream
// of messages; the other records when each arrives. The longest wait is the
// lost packet's recovery: every message behind it waits for it, in order.
//
//   1. A fast sender (a message every 5 ms): with the switch on, the peer's
//      early mask shows 3 later packets soon after the loss, so the packet goes
//      out again before the 100 ms resend timer (net_MinResendDelay). Measured
//      on 2026-11-01, three runs each: resent 109-124 ms after the loss with
//      the switch off, 47-93 ms with it on; median wait 126.5 / 78.6 ms.
//   2. The game's rate (a message every 66 ms, about 15 DATA packets a second
//      as measured in game): 3 later packets take about 200 ms, so only the
//      switch's resend timer, which follows the round trip, can come first.
//      In games at 50 ms round trip and 2 % loss a lost packet came back in a
//      median of 100.2 ms with the switch off and 66.5-68.7 ms with it on.
//
// Build: cmake --build --preset clang-x64-release --target scfa_fast_retransmit_tests
// Run:   build\clang-x64-release\tests\scfa_fast_retransmit_tests.exe   (exit code = failures)

#include "NetTestSupport.h"

#include "moho/net/CMessage.h"
#include "moho/net/CNetUDPConnector.h"
#include "moho/net/Common.h"
#include "moho/net/IMessageReceiver.h"
#include "moho/net/INetConnection.h"
#include "moho/net/INetConnector.h"
#include "moho/net/NetConVars.h"
#include "moho/net/NetPeerTransport.h"
#include "moho/net/NetTransportEnums.h"

#include <algorithm>
#include <gtest/gtest.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <print>
#include <string>
#include <thread>
#include <vector>

using namespace moho;

namespace
{
  using Clock = std::chrono::steady_clock;

  void Check(
    const bool ok,
    const char* what
  )
  {
    EXPECT_TRUE(ok) << what;
    std::println("{} {}", ok ? "ok  " : "FAIL", what);
  }

  constexpr unsigned kMessageType = 100;
  constexpr std::size_t kSequenceOffset = 9; // SNetPacketHeader::mSequenceNumber
  constexpr int kArmAt = 20;

  struct Arrivals final : IMessageReceiver
  {
    std::vector<int> order;
    std::vector<Clock::time_point> at;

    void ReceiveMessage(
      CMessage* message,
      CMessageDispatcher* /*dispatcher*/
    ) override
    {
      int index = -1;
      if (message->GetSize() >= 3 + sizeof(index)) {
        std::memcpy(&index, &message->mBuff[3], sizeof(index));
      }
      order.push_back(index);
      at.push_back(Clock::now());
    }
  };

  // Passes every datagram to the other connector, except the first send of
  // the first new DATA packet once `armed` is set (a sequence higher than any
  // sent before, so never a resend).
  struct LossyPipe final : INetPeerTransport
  {
    CNetUDPConnector* to = nullptr;
    std::uint32_t fromAddr = 0;
    std::uint16_t fromPort = 0;
    std::atomic<bool> armed{false};
    std::atomic<int> dropSequence{-1};
    std::atomic<int> dropped{0};
    std::atomic<int> resent{0};
    int highest = -1; // highest DATA sequence passed so far (the connector's thread only)
    Clock::time_point lostAt{};
    Clock::time_point resentAt{}; // its first resend

    void SendDatagram(
      const void* data,
      const std::size_t size
    ) override
    {
      const auto* bytes = static_cast<const unsigned char*>(data);
      if (size > kSequenceOffset + 1 && bytes[0] == PT_Data && armed.load()) {
        std::uint16_t sequence = 0;
        std::memcpy(&sequence, bytes + kSequenceOffset, sizeof(sequence));
        if (dropSequence.load() < 0 && static_cast<int>(sequence) > highest) {
          dropSequence = sequence;
          dropped = 1;
          lostAt = Clock::now();
          return; // lost on the way
        }
        if (sequence == dropSequence.load() && resent.fetch_add(1) == 0) {
          resentAt = Clock::now();
        }
      }
      if (size > kSequenceOffset + 1 && bytes[0] == PT_Data) {
        std::uint16_t sequence = 0;
        std::memcpy(&sequence, bytes + kSequenceOffset, sizeof(sequence));
        highest = std::max(highest, static_cast<int>(sequence));
      }
      NET_DeliverFromPeerTransport(to, fromAddr, fromPort, data, size);
    }
  };

  // One way of a handshake: `dropAll` loses every datagram; with `holdConnect` the next CONNECT is kept back (and any
  // after it lost) until Release() delivers it.
  struct HandshakePipe final : INetPeerTransport
  {
    CNetUDPConnector* to = nullptr;
    std::uint32_t fromAddr = 0;
    std::uint16_t fromPort = 0;
    std::atomic<bool> dropAll{false};
    std::atomic<bool> holdConnect{false};
    std::atomic<int> connects{0};
    std::atomic<bool> holding{false};
    std::mutex mutex;
    std::vector<unsigned char> held;

    void SendDatagram(
      const void* data,
      const std::size_t size
    ) override
    {
      const auto* bytes = static_cast<const unsigned char*>(data);
      if (size > 0 && bytes[0] == PT_Connect) {
        connects.fetch_add(1);
        if (holdConnect.load()) {
          std::lock_guard lock(mutex);
          if (held.empty()) {
            held.assign(bytes, bytes + size);
            holding = true;
          }
          return;
        }
      }
      if (dropAll.load()) {
        return;
      }
      NET_DeliverFromPeerTransport(to, fromAddr, fromPort, data, size);
    }

    bool Release()
    {
      std::vector<unsigned char> bytes;
      {
        std::lock_guard lock(mutex);
        bytes.swap(held);
      }
      if (bytes.empty()) {
        return false;
      }
      NET_DeliverFromPeerTransport(to, fromAddr, fromPort, bytes.data(), bytes.size());
      return true;
    }
  };

  void Write(
    INetConnection* c,
    const int index
  )
  {
    CMessage m(MessageType(static_cast<std::uint8_t>(kMessageType)));
    m.Append(reinterpret_cast<const char*>(&index), sizeof(index));
    const std::string filler(40, 'x');
    m.Append(filler.data(), filler.size());
    c->Write(m);
  }

  struct Result
  {
    bool inOrder = false;
    bool dropped = false;
    int resends = 0;
    double resendAfterMs = -1; // from the loss to the sender's first resend of that packet
    double longestWaitMs = 0;
    float pingAB = 0.0f; // each side's ping of the other at the end
    float pingBA = 0.0f;
    std::int64_t pingSamples = 0; // ping samples both sides took during the run
  };

  // A sends `count` messages to B, one every `intervalMs`; the first new
  // packet after message kArmAt is lost once. Returns the longest time a
  // message written from kArmAt on waited from its send to its arrival (the
  // earlier ones include the connection handshake).
  Result RunRetransmit(
    const int intervalMs,
    const int count,
    const bool fast
  )
  {
    net_FastRetransmit = fast ? 1 : 0;
    Result r;
    const std::int64_t samplesBefore = gNetTraffic.pingSamples.load();
    auto* a = static_cast<CNetUDPConnector*>(NET_MakeUDPConnector(0, {}));
    auto* b = static_cast<CNetUDPConnector*>(NET_MakeUDPConnector(0, {}));
    if (a == nullptr || b == nullptr) {
      return r;
    }
    constexpr std::uint32_t kAddrA = 0xC6336401; // 198.51.100.1
    constexpr std::uint32_t kAddrB = 0xC6336402; // 198.51.100.2
    auto toB = std::make_shared<LossyPipe>();
    toB->to = b;
    toB->fromAddr = kAddrA;
    toB->fromPort = 1;
    auto toA = std::make_shared<LossyPipe>();
    toA->to = a;
    toA->fromAddr = kAddrB;
    toA->fromPort = 2;
    NET_SetPeerTransport(a, kAddrB, 2, toB);
    NET_SetPeerTransport(b, kAddrA, 1, toA);

    INetConnection* ab = a->Connect(kAddrB, 2);
    INetConnection* ba = b->Accept(kAddrA, 1);
    Arrivals atB;
    ba->PushReceiver(kMessageType, kMessageType + 1, &atB);

    std::vector<Clock::time_point> sentAt(static_cast<std::size_t>(count));
    const Clock::time_point start = Clock::now();
    int next = 0;
    const auto deadline = start + std::chrono::milliseconds(intervalMs * count + 5000);
    while (static_cast<int>(atB.order.size()) < count && Clock::now() < deadline) {
      const Clock::time_point now = Clock::now();
      while (next < count && now >= start + std::chrono::milliseconds(intervalMs * next)) {
        if (next == kArmAt) {
          toB->armed = true; // the next DATA packet a sends is lost once
        }
        sentAt[static_cast<std::size_t>(next)] = Clock::now();
        Write(ab, next++);
        a->Push();
      }
      a->Pull();
      b->Pull();
      a->Push();
      b->Push();
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    r.inOrder = static_cast<int>(atB.order.size()) == count;
    for (int i = 0; r.inOrder && i < count; ++i) {
      r.inOrder = atB.order[static_cast<std::size_t>(i)] == i;
    }
    if (r.inOrder) {
      for (int i = kArmAt; i < count; ++i) {
        const double ms = std::chrono::duration<double, std::milli>(
                            atB.at[static_cast<std::size_t>(i)] - sentAt[static_cast<std::size_t>(i)]
        )
                            .count();
        r.longestWaitMs = std::max(r.longestWaitMs, ms);
      }
    }
    r.dropped = toB->dropped.load() == 1;
    r.resends = toB->resent.load();
    r.pingAB = ab->GetPing();
    r.pingBA = ba->GetPing();
    r.pingSamples = gNetTraffic.pingSamples.load() - samplesBefore;
    if (r.resends > 0) {
      r.resendAfterMs = std::chrono::duration<double, std::milli>(toB->resentAt - toB->lostAt).count();
    }

    ba->RemoveReceiver(kMessageType, kMessageType + 1, &atB);
    // Both gone before the next run, whose connectors may take their memory, which these pipes deliver to.
    Check(net_test::EndConnected(a, ab, b, ba), "both connectors gone before the next run");
    return r;
  }

  void Report(
    const char* label,
    const Result& r
  )
  {
    std::println(
      "  {}: lost packet dropped {}, sent again {} time(s), first resend {:.1f} ms after the loss, longest wait {:.1f} "
      "ms",
      label,
      r.dropped ? "yes" : "no",
      r.resends,
      r.resendAfterMs,
      r.longestWaitMs
    );
    Check(r.dropped && r.inOrder, "every message arrived once and in order after the loss");
  }
} // namespace

TEST(
  Existing_FastRetransmit,
  FastSender
)
{
  ASSERT_TRUE(NET_Init()) << "NET_Init failed";
  net_DuplicateGapMs = 0; // copies (default 20) would count as the lost packet's resend
  auto median = [](const int intervalMs, const int count, const bool fast, const char* label) {
    double resends[3];
    for (double& w : resends) {
      const Result r = RunRetransmit(intervalMs, count, fast);
      Report(label, r);
      w = r.resendAfterMs;
    }
    std::sort(resends, resends + 3);
    std::println("  {}: median first resend {:.1f} ms after the loss", label, resends[1]);
    return resends[1];
  };

  const double fastOff = median(5, 80, false, "message every 5 ms, net_FastRetransmit 0");
  const double fastOn = median(5, 80, true, "message every 5 ms, net_FastRetransmit 1");
  Check(fastOff >= 90, "switch off: the lost packet is resent by the timer (100 ms)");
  Check(fastOn >= 0 && fastOn + 20 <= fastOff, "switch on: it is resent at least 20 ms sooner");
  net_FastRetransmit = 0;
}

TEST(
  Existing_FastRetransmit,
  GameRate
)
{
  ASSERT_TRUE(NET_Init()) << "NET_Init failed";
  net_DuplicateGapMs = 0; // copies (default 20) would count as the lost packet's resend
  auto median = [](const int intervalMs, const int count, const bool fast, const char* label) {
    double resends[3];
    for (double& w : resends) {
      const Result r = RunRetransmit(intervalMs, count, fast);
      Report(label, r);
      w = r.resendAfterMs;
    }
    std::sort(resends, resends + 3);
    std::println("  {}: median first resend {:.1f} ms after the loss", label, resends[1]);
    return resends[1];
  };

  const double gameOff = median(66, 40, false, "message every 66 ms, net_FastRetransmit 0");
  const double gameOn = median(66, 40, true, "message every 66 ms, net_FastRetransmit 1");
  Check(gameOff >= 90, "game rate, switch off: resent by the timer (100 ms)");
  Check(gameOn >= 0 && gameOn + 20 <= gameOff, "game rate, switch on: resent at least 20 ms sooner");
  net_FastRetransmit = 0;
}

// Issue #529 (net_DuplicateGapMs): at the game's rate, the lost packet's copy 20 ms after its first send repairs the
// loss before any resend timer; every message still arrives once and in order (the copy of a packet that did arrive
// is dropped as a repeat), and the copies answer nothing: they add no ping samples and leave A's ping as it was. B's
// ping is not compared: B sends little but acknowledgements, so it takes a few samples, each timed to A's next DATA
// packet, which leaves at once or about 24 ms later (0.1 or 24 ms, by the run's phase alone). Then the default gate:
// no copy before the connection has resent something, copies after it.
TEST(
  Existing_FastRetransmit,
  Duplicates
)
{
  ASSERT_TRUE(NET_Init()) << "NET_Init failed";
  net_FastRetransmit = 0;
  net_DuplicateGapMs = 0;
  const Result plain = RunRetransmit(66, 40, false);
  Report("no copies", plain);

  net_DuplicateGapMs = 20;
  net_DuplicateLossySeconds = 0; // always
  const std::int64_t copiesBefore = gNetTraffic.duplicates.load();
  const Result copied = RunRetransmit(66, 40, false);
  const std::int64_t copies = gNetTraffic.duplicates.load() - copiesBefore;
  Report("a copy 20 ms after each DATA packet", copied);
  std::println(
    "  copies {}; ping a->b {:.1f} / {:.1f} ms, b->a {:.1f} / {:.1f} ms, samples {} / {} (without / with copies)",
    static_cast<long long>(copies),
    plain.pingAB,
    copied.pingAB,
    plain.pingBA,
    copied.pingBA,
    static_cast<long long>(plain.pingSamples),
    static_cast<long long>(copied.pingSamples)
  );
  Check(copies >= 30, "copies: about one for each DATA packet");
  Check(
    copied.resendAfterMs >= 15 && copied.resendAfterMs <= 45,
    "copies: the lost packet's copy leaves about 20 ms after it"
  );
  Check(copied.longestWaitMs + 40 <= plain.longestWaitMs, "copies: the longest wait is at least 40 ms shorter");
  Check(
    copied.pingSamples <= plain.pingSamples + copies / 4,
    "copies: no ping samples from the copies (at most a quarter as many more as there were copies)"
  );
  Check(std::abs(copied.pingAB - plain.pingAB) <= 10.0f, "copies: A's ping within 10 ms of the run without copies");

  net_DuplicateLossySeconds = 10; // the default: only after a resend
  const std::int64_t gatedBefore = gNetTraffic.duplicates.load();
  const Result gated = RunRetransmit(66, 40, false);
  const std::int64_t gatedCopies = gNetTraffic.duplicates.load() - gatedBefore;
  Report("copies after a resend only", gated);
  std::println("  gated copies {}", static_cast<long long>(gatedCopies));
  Check(gated.resendAfterMs >= 90, "gate: the first loss, before any resend, waits for the resend timer");
  Check(gatedCopies >= 5, "gate: after that resend the next DATA packets get copies");
  net_DuplicateGapMs = 0;
}

namespace
{
  struct LateConnectResult
  {
    bool held = false;         // a CONNECT of a's was kept back while b answered
    bool bothUp = false;       // a's first message reached b before that CONNECT
    bool delivered = false;    // the late CONNECT then reached b
    bool bUp = false;          // b's connection to a is still up after it
    bool aliveAfter = false;   // a's next message reached b
    bool pendingAfter = false; // b made a new pending connection for a
  };

  // Both sides connect to each other, as the game's peers do. b's datagrams are lost at first, so a keeps sending
  // CONNECTs while b answers the first; one of them is kept back, b's ANSWER is let through, a comes up and its first
  // message brings b up, and only then does the kept CONNECT arrive: the late copy that jitter delivers after the DATA
  // the peer sent a few ms after it (issue #529, a 16 % loss lab game that never started).
  LateConnectResult RunLateConnect(
    const bool guard
  )
  {
    net_LateConnectGuard = guard ? 1 : 0;
    LateConnectResult r;
    auto* a = static_cast<CNetUDPConnector*>(NET_MakeUDPConnector(0, {}));
    auto* b = static_cast<CNetUDPConnector*>(NET_MakeUDPConnector(0, {}));
    if (a == nullptr || b == nullptr) {
      return r;
    }
    constexpr std::uint32_t kAddrA = 0xC6336401; // 198.51.100.1
    constexpr std::uint32_t kAddrB = 0xC6336402; // 198.51.100.2
    auto toB = std::make_shared<HandshakePipe>();
    toB->to = b;
    toB->fromAddr = kAddrA;
    toB->fromPort = 1;
    auto toA = std::make_shared<HandshakePipe>();
    toA->to = a;
    toA->fromAddr = kAddrB;
    toA->fromPort = 2;
    toA->dropAll = true;
    NET_SetPeerTransport(a, kAddrB, 2, toB);
    NET_SetPeerTransport(b, kAddrA, 1, toA);

    INetConnection* ab = a->Connect(kAddrB, 2);
    INetConnection* ba = b->Connect(kAddrA, 1);
    Arrivals atB;
    ba->PushReceiver(kMessageType, kMessageType + 1, &atB);

    // a's first CONNECT puts b in Answering; wait for a's resend a second later, then keep the next one back.
    (void)net_test::Pump(a, b, [&] {
      return toB->connects.load() >= 2;
    });
    toB->holdConnect = true;
    r.held = net_test::Pump(a, b, [&] {
      return toB->holding.load();
    });
    toA->dropAll = false;
    Write(ab, 0);
    r.bothUp = net_test::Pump(a, b, [&] {
      return atB.order.size() >= 1;
    });

    r.delivered = toB->Release();
    (void)net_test::Pump(a, b, [&, until = Clock::now() + std::chrono::milliseconds(200)] {
      return Clock::now() >= until;
    });
    {
      fa::recursive_mutex::scoped_lock lock{b->lock_};
      r.bUp = static_cast<CNetUDPConnection*>(ba)->GetConnectionState() == kNetStateEstablishing;
    }
    Write(ab, 1);
    r.aliveAfter = net_test::Pump(a, b, [&] {
      return atB.order.size() >= 2;
    });
    u_long pendingAddr = 0;
    u_short pendingPort = 0;
    r.pendingAfter = b->FindNextAddress(pendingAddr, pendingPort);

    ba->RemoveReceiver(kMessageType, kMessageType + 1, &atB);
    (void)net_test::EndConnected(a, ab, b, ba);
    net_LateConnectGuard = 1;
    return r;
  }
} // namespace

// Issue #529 (net_LateConnectGuard): a late CONNECT of the session a connection is already up with. As shipped (0) it
// ends the connection and leaves a pending one that nothing accepts once the game loads; with the guard (the default)
// the connection stays up and carries the next message.
TEST(
  Existing_FastRetransmit,
  LateConnect
)
{
  ASSERT_TRUE(NET_Init()) << "NET_Init failed";
  net_FastRetransmit = 0;
  for (const bool guard : {false, true}) {
    const LateConnectResult r = RunLateConnect(guard);
    std::println(
      "  net_LateConnectGuard {}: held {}, up before {}, delivered {}, b up after {}, next message {}, new pending {}",
      guard ? 1 : 0,
      r.held,
      r.bothUp,
      r.delivered,
      r.bUp,
      r.aliveAfter,
      r.pendingAfter
    );
    Check(r.held && r.bothUp && r.delivered, "a CONNECT kept back, both sides up, then the CONNECT delivered");
    if (guard) {
      Check(r.bUp && r.aliveAfter && !r.pendingAfter, "guard: b's connection stays up and carries the next message");
    } else {
      Check(!r.bUp && !r.aliveAfter && r.pendingAfter, "as shipped: b's connection ends and a pending one is made");
    }
  }
}
