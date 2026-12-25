// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "NetGameChannel.h"

#include "CNetUDPConnection.h"
#include "CNetUDPConnector.h"
#include "NetConVars.h"
#include "NetPeerTransport.h"
#include "SNetPacket.h"
#include "scfa/core/utils/Logging.h"
#include "remote/net/DatagramCipher.h"
#include "remote/net/NetChannel.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace moho
{
  namespace
  {
    namespace rn = scfa::remote::net;

    // The first byte of each reliable message on the channel.
    constexpr std::uint8_t kStreamBytes = 1; // then stream bytes
    constexpr std::uint8_t kStreamEnd = 2;   // the sender closed its stream

    // How often SendData wakes while the channel has something in flight or an ack is owed (ms): the channel's ack
    // delay is 10 ms and its repeat interval 30 ms.
    constexpr int kBusyWakeMs = 5;
    constexpr int kIdleWakeMs = 100;

    struct GameChannel
    {
      explicit GameChannel(
        const rn::ChannelConfig& config
      )
        : channel(config)
      {}

      rn::NetChannel channel;
      // Issue #799: the peer's address and the channel's smoothed round trip (-1: no sample), read by the network panel
      // under the table's lock.
      std::uint32_t addr = 0;
      std::uint16_t port = 0;
      std::int64_t roundTripUs = -1;
      std::uint64_t datagramsSent = 0;
      std::uint32_t loggedBackoff = 0; // net_DebugLevel >= 2: the last resend backoff logged
      std::uint64_t nextStatsUs = 0;   // net_GameChannelStatsSec: when the next CHANSTATS line is due
      // Issue #805: each datagram from the peer by what the channel made of it (rn::ReceiveResult). The channel's own
      // counts leave out what it turned away once closed.
      std::array<std::uint64_t, 6> received{};
    };

    // Keyed by connection. Every use but the destructor's holds the connector lock; the destructor may run on the
    // connector's thread after it let go of a connection, so the table has its own lock too.
    struct Table
    {
      std::mutex lock;
      std::unordered_map<const CNetUDPConnection*, std::unique_ptr<GameChannel>> channels;
    };

    Table& Channels()
    {
      static Table* const table = new Table(); // used by connector threads until they end; never destroyed
      return *table;
    }

    GameChannel* Find(
      const CNetUDPConnection* connection
    )
    {
      Table& t = Channels();
      std::scoped_lock lock(t.lock);
      const auto it = t.channels.find(connection);
      return it == t.channels.end() ? nullptr : it->second.get();
    }

    rn::ChannelConfig GameChannelConfig()
    {
      rn::ChannelConfig config;
      config.reliableRepeats = static_cast<std::uint32_t>(std::clamp(net_GameChannelRepeats, 0, 8));
      config.redundancy = 0;
      // No lane messages here, so the lane's repeat interval is the reliable repeats' first gap alone.
      config.redundantRepeatUs = static_cast<std::uint64_t>(std::clamp(net_GameChannelRepeatMs, 5, 1000)) * 1000;
      // The connection has its own liveness check (10 s without a datagram); the channel never times out by itself.
      config.timeoutUs = 24ull * 3600 * 1000 * 1000;
      // A keepalive at least every 250 ms, so only an outage leaves resendAfterSilenceUs without a datagram.
      config.keepaliveIntervalUs = 250'000;
      // A few datagrams per call, each counted against net_MaxSendRate as a shipped packet is (SendPacket), so the
      // connector's backlog check paces bulk data (a large order, a rejoin's save) as it always has.
      config.maxDatagramsPerPoll = 8;
      // net_GameChannelRepeatHoldMs: repeats only while the link loses; 0 (default), always (the measurements:
      // at most 11 % fewer bytes, but on a 0.5 % loss link more than twice the order delay needed).
      config.reliableRepeatHoldUs = static_cast<std::uint64_t>(std::max(net_GameChannelRepeatHoldMs, 0)) * 1000;
      // After an outage the first datagram from the peer sends everything in flight again at once.
      config.resendAfterSilenceUs = 500'000;
      return config;
    }
  } // namespace

  void NET_ForgetGameChannel(
    const CNetUDPConnection* const connection
  )
  {
    Table& t = Channels();
    std::scoped_lock lock(t.lock);
    t.channels.erase(connection);
  }

  double NET_GameChannelRoundTripMs(
    const std::uint32_t addr,
    const std::uint16_t port
  )
  {
    Table& t = Channels();
    std::scoped_lock lock(t.lock);
    for (const auto& [connection, channel] : t.channels) {
      (void)connection;
      if (channel->addr == addr && channel->port == port && channel->roundTripUs >= 0) {
        return static_cast<double>(channel->roundTripUs) / 1000.0;
      }
    }
    return -1.0;
  }

  bool CNetUDPConnection::InGameChannel() const
  {
    return Find(this) != nullptr;
  }

  std::string CNetUDPConnection::GameChannelReceiveSummary() const
  {
    const GameChannel* const gc = Find(this);
    if (gc == nullptr) {
      return {};
    }
    const auto& n = gc->received;
    const auto at = [&n](const rn::ReceiveResult r) {
      return static_cast<unsigned long long>(n[static_cast<std::size_t>(r)]);
    };
    const char* state = "connecting";
    switch (gc->channel.State()) {
    case rn::ChannelState::Connecting:
      break;
    case rn::ChannelState::Connected:
      state = "connected";
      break;
    case rn::ChannelState::TimedOut:
      state = "timed out";
      break;
    case rn::ChannelState::Failed:
      state = "closed: the peer broke the protocol";
      break;
    }
    char text[320];
    std::snprintf(
      text,
      sizeof(text),
      "%llu datagrams from the peer: %llu taken; turned away: %llu duplicate, %llu too old, %llu malformed, %llu "
      "unauthenticated, %llu after the channel closed; channel %s, %llu datagrams sent",
      at(rn::ReceiveResult::Accepted) + at(rn::ReceiveResult::Duplicate) + at(rn::ReceiveResult::TooOld) +
        at(rn::ReceiveResult::Malformed) + at(rn::ReceiveResult::Unauthenticated) + at(rn::ReceiveResult::Closed),
      at(rn::ReceiveResult::Accepted),
      at(rn::ReceiveResult::Duplicate),
      at(rn::ReceiveResult::TooOld),
      at(rn::ReceiveResult::Malformed),
      at(rn::ReceiveResult::Unauthenticated),
      at(rn::ReceiveResult::Closed),
      state,
      static_cast<unsigned long long>(gc->datagramsSent)
    );
    return text;
  }

  bool CNetUDPConnection::StartGameChannel()
  {
    if (Find(this) != nullptr) {
      return true;
    }
    if (net_GameChannel == 0) {
      return false;
    }
    rn::ChannelKeys keys;
    bool keyed = false;
    if (!NET_PeerTransportOffersGameChannel(mConnector, GetAddr(), GetPort(), keys, keyed)) {
      return false;
    }
    auto channel = std::make_unique<GameChannel>(GameChannelConfig());
    channel->addr = GetAddr();
    channel->port = GetPort();
    if (keyed) {
      keyed = channel->channel.SetKeys(keys);
    }
    rn::WipeKey(keys.send);
    rn::WipeKey(keys.receive);
    {
      Table& t = Channels();
      std::scoped_lock lock(t.lock);
      t.channels[this] = std::move(channel);
    }
    scfa::Logf(
      "NET: %s carries its stream on the game channel (%s)", ToString().c_str(), keyed ? "encrypted" : "not encrypted"
    );
    return true;
  }

  int CNetUDPConnection::GameChannelSendData(
    const std::int64_t nowUs
  )
  {
    GameChannel* const gc = Find(this);
    rn::NetChannel& channel = gc->channel;
    const auto now = static_cast<std::uint64_t>(nowUs);
    if (const rn::ChannelStats& stats = channel.Stats(); stats.rttSamples > 0) {
      Table& t = Channels();
      std::scoped_lock lock(t.lock);
      gc->roundTripUs = static_cast<std::int64_t>(stats.rttSmoothedUs);
    }

    // The stream: held, as DATA packets are, until it is flushed, net_SendDelay has passed or a packet's worth waits
    // (HasPacketWaiting); then all of it goes into the channel at once.
    const bool hold = nowUs <= mSendBy.mTime && mFlushedOutputData == 0 &&
      mPendingOutputData.GetLength() < static_cast<unsigned int>(kNetPacketMaxPayload);
    if (!hold) {
      if (mOutputFlushPending) {
        if (mOutputFilterStream) {
          mOutputFilterStream->VirtFlush();
        }
        mPendingOutputData.VirtFlush();
        mOutputFlushPending = false;
      }
      const unsigned int length = mPendingOutputData.GetLength();
      if (length != 0) {
        std::vector<std::uint8_t> message(1 + static_cast<std::size_t>(length));
        message[0] = kStreamBytes;
        mPendingOutputData.Read(reinterpret_cast<char*>(message.data() + 1), length);
        mTotalBytesSent += length;
        mTotalBytesSentMD5.Update(message.data() + 1, length);
        (void)channel.SendReliable(message.data(), message.size());
      }
      mFlushedOutputData = 0;
      if (!mOutputFlushPending) {
        mSendBy.mTime = 0;
      }
    }
    // Close(): the end of the stream, once everything before it went in.
    if (
      !mSentShutdown && mPendingOutputData.mReadHead == mPendingOutputData.mReadEnd && mPendingOutputData.VirtAtEnd()
    ) {
      const std::uint8_t end = kStreamEnd;
      (void)channel.SendReliable(&end, 1);
      mSentShutdown = true;
    }

    // An ACK still owed for a shipped packet (the handshake's ANSWER), so the peer's side completes as shipped.
    if (mInResponseTo != 0 && nowUs >= mSendBy.mTime) {
      SendPacket(NewPacket(true, 0, PT_Ack));
    }

    std::vector<std::vector<std::uint8_t>> datagrams;
    channel.Poll(now, datagrams);
    for (const std::vector<std::uint8_t>& d : datagrams) {
      mSendTime = static_cast<int>(d.size()) + GetSentTime(nowUs);
      mLastSend.mTime = nowUs;
      if (NET_SendThroughPeerTransport(mConnector, GetAddr(), GetPort(), d.data(), d.size())) {
        ++gc->datagramsSent;
        gNetTraffic.packets.fetch_add(1, std::memory_order_relaxed);
        gNetTraffic.bytes.fetch_add(static_cast<std::int64_t>(d.size()), std::memory_order_relaxed);
      }
    }
    const rn::ChannelStats& stats = channel.Stats();
    if (net_DebugLevel >= 2 && stats.rtoBackoff != gc->loggedBackoff) {
      // Added in our engine implementation (issue #529 follow-up): resend timeouts in a row on this
      // connection, on the wall clock every process on the machine shares, to set against BEATIN/ACKIN lines
      // when the game stands still.
      const double wallMs =
        std::chrono::duration<double, std::milli>(std::chrono::system_clock::now().time_since_epoch()).count();
      scfa::Debugf(
        "CHANRTO %s backoff %u timeouts %llu rto %llu at %.3f",
        ToString().c_str(),
        stats.rtoBackoff,
        static_cast<unsigned long long>(stats.rtoTimeouts),
        static_cast<unsigned long long>(stats.rtoUs),
        wallMs
      );
      gc->loggedBackoff = stats.rtoBackoff;
    }
    if (net_GameChannelStatsSec > 0 && now >= gc->nextStatsUs) {
      // Issue #529: how this connection finds its losses (the network model's channel rules against the lab).
      if (gc->nextStatsUs != 0) {
        scfa::Logf(
          "CHANSTATS %s sent %llu lost %llu spurious %llu timeouts %llu resets %llu threshold %u eighths %u rtt %.1f "
          "rto %.1f",
          ToString().c_str(),
          static_cast<unsigned long long>(gc->datagramsSent),
          static_cast<unsigned long long>(stats.datagramsLost),
          static_cast<unsigned long long>(stats.spuriousLosses),
          static_cast<unsigned long long>(stats.rtoTimeouts),
          static_cast<unsigned long long>(stats.reorderResets),
          stats.reorderThreshold,
          stats.reorderTimeEighths,
          static_cast<double>(stats.rttSmoothedUs) / 1000.0,
          static_cast<double>(stats.rtoUs) / 1000.0
        );
      }
      gc->nextStatsUs = now + static_cast<std::uint64_t>(net_GameChannelStatsSec) * 1'000'000ull;
    }
    if (stats.rttSamples > 0) {
      mPingTime = static_cast<float>(stats.rttSmoothedUs) / 1000.0f;
    }
    mLastKeepAlive = nowUs;

    // Goodbye as shipped, once the stream's end is acked.
    if (mScheduleDestroy && mSentShutdown && channel.ReliableUnacked() == 0) {
      SNetPacket* const goodbye = NewGoodbyePacket();
      mDestroyed = true;
      SendPacket(goodbye);
      return -1;
    }

    // A full batch: call again at once (the connector's backlog check decides whether it may send now).
    if (datagrams.size() >= GameChannelConfig().maxDatagramsPerPoll) {
      return 0;
    }
    const bool busy = channel.ReliableUnacked() != 0 || stats.redundantUnacked != 0 || !datagrams.empty();
    int wake = busy ? kBusyWakeMs : kIdleWakeMs;
    if (mSendBy.mTime != 0) {
      wake = std::min(wake, TimeSince(mSendBy.mTime));
    }
    return wake;
  }

  void CNetUDPConnection::ProcessGameChannelDatagram(
    const std::uint8_t* const data,
    const std::size_t size
  )
  {
    // The peer finished its handshake first and went to the channel: its datagrams complete ours, as its ACK would.
    if (Find(this) == nullptr && (mState != kNetStateAnswering || !StartGameChannel())) {
      return;
    }
    if (mState == kNetStateAnswering) {
      CreateFilterStream();
    } else if (mState == kNetStateTimedOut) {
      mState = kNetStateEstablishing;
    }
    if (mState != kNetStateEstablishing) {
      return;
    }
    GameChannel* const gc = Find(this);
    if (gc == nullptr) {
      return;
    }
    const std::int64_t nowUs = mConnector->GetTime();
    const rn::ReceiveResult result = gc->channel.Receive(data, size, static_cast<std::uint64_t>(nowUs));
    const auto reason = static_cast<std::size_t>(result);
    if (reason < gc->received.size()) {
      ++gc->received[reason];
    }
    if (result != rn::ReceiveResult::Accepted) {
      return;
    }
    mLastRecv = nowUs;
    std::vector<std::uint8_t> message;
    bool progressed = false;
    while (gc->channel.TakeReliable(message)) {
      if (message.empty() || mReceivedEndOfInput) {
        continue;
      }
      if (message[0] == kStreamBytes && message.size() > 1) {
        ConsumeInputBytes(reinterpret_cast<const char*>(message.data() + 1), message.size() - 1);
      } else if (message[0] == kStreamEnd) {
        ConsumeEndOfInput();
      }
      progressed = true;
    }
    if (progressed && mConnector->mSelectedEvent) {
      SetEvent(mConnector->mSelectedEvent);
    }
  }
} // namespace moho
