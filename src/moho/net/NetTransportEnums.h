// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "legacy/containers/String.h"

namespace moho
{
  enum ENetConnectionState
  {
    kNetStatePending = 0,
    kNetStateConnecting = 1,
    kNetStateAnswering = 2,
    kNetStateEstablishing = 3,
    kNetStateTimedOut = 4,
    kNetStateErrored = 5,
  };

  enum EPacketType : uint8_t
  {
    /**
     * Handshake from initiator.
     */
    PT_Connect = 0,

    /**
     * Handshake reply.
     */
    PT_Answer = 1,

    /**
     * Reserved/legacy control packet (recognized but not implemented in current FA path).
     */
    PT_ResetSerial = 2,

    /**
     * Reserved/legacy control packet (recognized but not implemented in current FA path).
     */
    PT_SerialReset = 3,

    /**
     * Reliable payload data frame.
     */
    PT_Data = 4,

    /**
     * Ack-only frame.
     */
    PT_Ack = 5,

    /**
     * Keep-alive/liveness frame.
     */
    PT_KeepAlive = 6,

    /**
     * Shutdown/goodbye frame.
     */
    PT_Goodbye = 7,

    /**
     * NAT traversal helper frame.
     */
    PT_NATTraversal = 8,

    PT_NumTypes
  };

  void NetPacketTypeToStr(EPacketType state, fa::string& out);
  const char* NetConnectionStateToStr(ENetConnectionState state);

  enum ENetCompressionMethod : uint8_t
  {
    NETCOMP_None = 0,
    NETCOMP_Deflate = 1,
  };

  enum class ENetProtocolType : int32_t
  {
    kNone = 0,
    kTcp = 1,
    kUdp = 2
  };
} // namespace moho
