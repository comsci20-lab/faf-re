// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Added in our engine implementation (issue #799): the per-peer counts the network panel shows, from packet headers.

#include "netlink/GameCounters.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

namespace
{
  constexpr unsigned char kConnect = 0;
  constexpr unsigned char kData = 4;
  constexpr unsigned char kAck = 5;
  constexpr unsigned char kNatTraversal = 8;

  // A 15-byte game packet header: type +0, serial +5, sequence +9 (little-endian).
  std::array<unsigned char, 15> Packet(
    const unsigned char type,
    const std::uint16_t serial,
    const std::uint16_t sequence
  )
  {
    std::array<unsigned char, 15> p{};
    p[0] = type;
    p[5] = static_cast<unsigned char>(serial & 0xFF);
    p[6] = static_cast<unsigned char>(serial >> 8);
    p[9] = static_cast<unsigned char>(sequence & 0xFF);
    p[10] = static_cast<unsigned char>(sequence >> 8);
    return p;
  }

  void Send(
    scfa::netlink::GameCounters& c,
    const unsigned char type,
    const std::uint16_t serial,
    const std::uint16_t sequence
  )
  {
    const auto p = Packet(type, serial, sequence);
    c.OnSent(p.data(), p.size());
  }
} // namespace

TEST(
  GameCounters,
  AResendTakesANewSerialAndACopyKeepsTheFirstOne
)
{
  scfa::netlink::GameCounters c;
  Send(c, kData, 1, 1);
  Send(c, kData, 2, 2);
  Send(c, kData, 1, 1); // a copy of the first: same serial and sequence
  Send(c, kAck, 3, 0);
  Send(c, kData, 4, 1); // the first again under a new serial: a resend
  Send(c, kData, 2, 2); // a copy of the second, behind newer serials
  EXPECT_EQ(c.sent, 6u);
  EXPECT_EQ(c.dataResends, 1u);
  EXPECT_EQ(c.dataCopies, 2u);
}

TEST(
  GameCounters,
  OnlyCopiesLeaveTheResendCountAtZero
)
{
  // A link that loses nothing but sends every packet twice, as net_DuplicateGapMs does.
  scfa::netlink::GameCounters c;
  for (std::uint16_t i = 1; i <= 500; ++i) {
    Send(c, kData, i, i);
    Send(c, kData, i, i);
  }
  EXPECT_EQ(c.dataResends, 0u);
  EXPECT_EQ(c.dataCopies, 500u);
}

TEST(
  GameCounters,
  SerialsAndSequencesWrapAt16Bits
)
{
  scfa::netlink::GameCounters c;
  Send(c, kData, 0xFFFE, 0xFFFE);
  Send(c, kData, 0xFFFF, 0xFFFF);
  Send(c, kData, 0x0000, 0x0000); // new after the wrap
  Send(c, kData, 0xFFFF, 0xFFFF); // a copy from before the wrap
  Send(c, kData, 0x0001, 0xFFFE); // a resend from before the wrap
  EXPECT_EQ(c.dataResends, 1u);
  EXPECT_EQ(c.dataCopies, 1u);
}

TEST(
  GameCounters,
  ANewConnectionStartingOverIsNeitherACopyNorAResend
)
{
  scfa::netlink::GameCounters c;
  for (std::uint16_t i = 1; i <= 3000; ++i) {
    Send(c, kData, i, i);
  }
  // A new connection to the same peer numbers from 1 again.
  Send(c, kData, 1, 1);
  Send(c, kData, 2, 2);
  Send(c, kData, 3, 1); // and then resends its first packet
  EXPECT_EQ(c.dataCopies, 0u);
  EXPECT_EQ(c.dataResends, 1u);
}

TEST(
  GameCounters,
  ANewConnectionsHandshakeStartsOverEvenSoonAfterTheOldOne
)
{
  scfa::netlink::GameCounters c;
  for (std::uint16_t i = 1; i <= 500; ++i) {
    Send(c, kData, i, i);
  }
  // The new connection's CONNECT and first data, numbered from 1 again.
  Send(c, kConnect, 1, 0);
  Send(c, kData, 2, 1);
  Send(c, kData, 3, 2);
  Send(c, kData, 2, 1); // a copy
  Send(c, kData, 4, 1); // a resend
  EXPECT_EQ(c.dataCopies, 1u);
  EXPECT_EQ(c.dataResends, 1u);
}

TEST(
  GameCounters,
  NatTraversalMessagesLeaveTheSerialsAlone
)
{
  scfa::netlink::GameCounters c;
  for (std::uint16_t i = 1; i <= 3000; ++i) {
    Send(c, kData, i, i);
  }
  Send(c, kNatTraversal, 0, 0); // no serial: whatever bytes follow the type
  Send(c, kData, 3001, 1);      // a resend of the first packet
  EXPECT_EQ(c.dataResends, 1u);
  EXPECT_EQ(c.dataCopies, 0u);
}

TEST(
  GameCounters,
  ShortOrUnknownPacketsCountOnlyAsSent
)
{
  scfa::netlink::GameCounters c;
  const unsigned char tiny[3] = {kData, 0, 0};
  c.OnSent(tiny, sizeof(tiny));
  Send(c, 200, 1, 1);
  Send(c, kData, 1, 1);
  Send(c, kData, 1, 1);
  EXPECT_EQ(c.sent, 4u);
  EXPECT_EQ(c.dataResends, 0u);
  EXPECT_EQ(c.dataCopies, 1u);
}
