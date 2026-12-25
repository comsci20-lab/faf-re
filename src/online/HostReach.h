// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "online/PortMapping.h"

// Added in our engine implementation (issue #802): whether other players can reach a server game the player hosts.
// Public STUN servers (RFC 8489 Binding) say which outside address and port this computer's datagrams leave from; the
// router's port mapping (PortMapping.h) says what it forwards. Together they tell a forwarded port from one behind a
// second router or the provider's shared address (carrier-grade NAT), where no forward on the home router helps.

namespace scfa::online
{
  using StunTransactionId = std::array<std::uint8_t, 12>;

  /** A Binding Request with no attributes. */
  [[nodiscard]] std::vector<std::uint8_t> StunBindingRequest(const StunTransactionId& id);

  struct SStunMapped
  {
    std::string host; ///< a.b.c.d, or an IPv6 address without brackets
    std::uint16_t port = 0;
  };
  /** The outside address a Binding Response for `id` reports (XOR-MAPPED-ADDRESS, else MAPPED-ADDRESS). */
  [[nodiscard]] std::optional<SStunMapped>
  ParseStunBindingResponse(std::span<const std::uint8_t> datagram, const StunTransactionId& id);

  struct SStunAnswer
  {
    std::string server; ///< as asked: "name:port"
    bool answered = false;
    SStunMapped mapped;
    std::string error; ///< why not, when it didn't answer
  };
  /**
   * Asks every server in `servers` ("name:port") from one IPv4 socket on a free port, resending every half second,
   * until all have answered, `limit` passes or `stop` is set. Blocks: DNS lookups included.
   */
  [[nodiscard]] std::vector<SStunAnswer> RunStunCheck(
    const std::vector<std::string>& servers,
    std::chrono::milliseconds limit,
    const std::atomic<bool>* stop = nullptr
  );

  enum class EHostReach
  {
    Unknown, ///< nothing could be checked
    Open,    ///< the port is forwarded, or this computer has the outside address
    Closed,  ///< no forward: players can't join unless one is made by hand
    Behind,  ///< forwarded, but another router or the provider's NAT is in front
  };

  /** Why, for the line the player reads (the launcher words it in the player's language). */
  enum class EReachCause
  {
    None,
    Direct,              ///< this computer has a public address
    Forwarded,           ///< the router forwards the port
    ForwardedCarrierNat, ///< forwarded, but the router's outside address is the provider's shared one
    ForwardedDoubleNat,  ///< forwarded, but another router is in front
    NotForwarded,        ///< the router didn't forward it (one made by hand may still be there)
    NotYet,              ///< the router hasn't answered
    MappingOff,          ///< the player turned the game's forward off
  };

  struct SHostReach
  {
    EHostReach reach = EHostReach::Unknown;
    std::string host;       ///< the outside address to list; empty: the master fills in the one it sees
    std::uint16_t port = 0; ///< the outside port to list
    EReachCause cause = EReachCause::None;
    std::string protocol; ///< the router's: "UPnP", "NAT-PMP", "PCP"
    std::string text;     ///< one line for the log, in English
  };
  /** The English line for `cause` (the log's; the launcher has its own, translated). */
  [[nodiscard]] std::string ReachText(EReachCause cause, std::uint16_t port, const std::string& protocol);
  /**
   * What the listing says and the player is told, for a server on `port`: `publicHost` (set by hand) wins; else the
   * address the STUN servers agree on, else the router's. `mappingOn` false: the player turned port mapping off.
   */
  [[nodiscard]] SHostReach DecideHostReach(
    std::uint16_t port,
    const std::string& publicHost,
    bool mappingOn,
    const SPortMappingResult& mapping,
    const std::vector<SStunAnswer>& stun
  );
} // namespace scfa::online
