// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// Added in our engine implementation, game channel (net_GameChannel).
//
// Between two players whose links both offer it (the "s+" mark in the ICE ufrag, NetPeerTransport.h), a connection's
// stream travels on a net channel (src/remote/net, docs/network/NET_CHANNEL.md) once the shipped handshake is done, in
// place of the shipped DATA packets: one layer of acks with RTT-based loss detection, each new range repeated in the
// next two datagrams until acked so a lost datagram rarely costs a resend wait, no 32-packet window and no 2 KB/s rate
// cap. The bytes are the same stream, deflated as before, so what arrives, and in which order, does not change.

#include <cstdint>

namespace moho
{
  class CNetUDPConnection;

  /// Drops a connection's game channel (its destructor).
  void NET_ForgetGameChannel(const CNetUDPConnection* connection);

  /// Issue #799: the smoothed round trip, in ms, of the game channel to that peer address and port (host order); -1
  /// when no connection there is on the channel or it has no sample yet. Any thread.
  [[nodiscard]] double NET_GameChannelRoundTripMs(std::uint32_t addr, std::uint16_t port);
} // namespace moho
