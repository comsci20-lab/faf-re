// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "online/HostReach.h"

#include <condition_variable>
#include <cstdio>
#include <memory>
#include <mutex>
#include <random>
#include <thread>

#include "remote/net/UdpSocket.h"

// Added in our engine implementation: see HostReach.h.

namespace scfa::online
{
  namespace
  {
    constexpr std::uint32_t kMagicCookie = 0x2112A442u;
    constexpr std::uint16_t kBindingRequest = 0x0001u;
    constexpr std::uint16_t kBindingSuccess = 0x0101u;
    constexpr std::uint16_t kMappedAddress = 0x0001u;
    constexpr std::uint16_t kXorMappedAddress = 0x0020u;
    constexpr std::uint16_t kXorMappedAddressOld = 0x8020u; // before RFC 5389 took 0x0020; some servers still send it
    constexpr std::size_t kHeader = 20;

    [[nodiscard]] std::uint16_t Read16(
      const std::span<const std::uint8_t> bytes,
      const std::size_t at
    )
    {
      return static_cast<std::uint16_t>((bytes[at] << 8u) | bytes[at + 1]);
    }

    [[nodiscard]] std::uint32_t Read32(
      const std::span<const std::uint8_t> bytes,
      const std::size_t at
    )
    {
      return (static_cast<std::uint32_t>(bytes[at]) << 24u) | (static_cast<std::uint32_t>(bytes[at + 1]) << 16u) |
        (static_cast<std::uint32_t>(bytes[at + 2]) << 8u) | bytes[at + 3];
    }

    /** An address attribute's value; `xorred` undoes the XOR with the cookie (and the transaction id for IPv6). */
    [[nodiscard]] std::optional<SStunMapped> ReadAddress(
      const std::span<const std::uint8_t> value,
      const bool xorred,
      const StunTransactionId& id
    )
    {
      if (value.size() < 8) {
        return std::nullopt;
      }
      const std::uint8_t family = value[1];
      SStunMapped out;
      out.port = Read16(value, 2);
      if (xorred) {
        out.port = static_cast<std::uint16_t>(out.port ^ (kMagicCookie >> 16u));
      }
      if (family == 0x01u) {
        std::uint32_t ip = Read32(value, 4);
        if (xorred) {
          ip ^= kMagicCookie;
        }
        char text[16];
        std::snprintf(
          text, sizeof(text), "%u.%u.%u.%u", (ip >> 24u) & 0xFFu, (ip >> 16u) & 0xFFu, (ip >> 8u) & 0xFFu, ip & 0xFFu
        );
        out.host = text;
        return out;
      }
      if (family == 0x02u && value.size() >= 20) {
        remote::net::IpAddress ip{};
        for (std::size_t i = 0; i < 16; ++i) {
          std::uint8_t mask = 0;
          if (xorred) {
            mask = i < 4 ? static_cast<std::uint8_t>(kMagicCookie >> (24u - 8u * i)) : id[i - 4];
          }
          ip[i] = static_cast<std::uint8_t>(value[4 + i] ^ mask);
        }
        out.host = remote::net::AddressText(ip);
        return out;
      }
      return std::nullopt;
    }

    [[nodiscard]] StunTransactionId RandomId(
      std::random_device& source
    )
    {
      StunTransactionId id{};
      for (std::uint8_t& byte : id) {
        byte = static_cast<std::uint8_t>(source() & 0xFFu);
      }
      return id;
    }
  } // namespace

  std::vector<std::uint8_t> StunBindingRequest(
    const StunTransactionId& id
  )
  {
    std::vector<std::uint8_t> out(kHeader, 0u);
    out[0] = static_cast<std::uint8_t>(kBindingRequest >> 8u);
    out[1] = static_cast<std::uint8_t>(kBindingRequest & 0xFFu);
    // out[2..3]: no attributes
    for (std::size_t i = 0; i < 4; ++i) {
      out[4 + i] = static_cast<std::uint8_t>(kMagicCookie >> (24u - 8u * i));
    }
    std::copy(id.begin(), id.end(), out.begin() + 8);
    return out;
  }

  std::optional<SStunMapped> ParseStunBindingResponse(
    const std::span<const std::uint8_t> datagram,
    const StunTransactionId& id
  )
  {
    if (datagram.size() < kHeader || Read16(datagram, 0) != kBindingSuccess || Read32(datagram, 4) != kMagicCookie) {
      return std::nullopt;
    }
    if (!std::equal(id.begin(), id.end(), datagram.begin() + 8)) {
      return std::nullopt;
    }
    const std::size_t length = Read16(datagram, 2);
    if (length % 4u != 0u || kHeader + length > datagram.size()) {
      return std::nullopt;
    }
    std::optional<SStunMapped> plain;
    std::size_t at = kHeader;
    const std::size_t end = kHeader + length;
    while (at + 4 <= end) {
      const std::uint16_t type = Read16(datagram, at);
      const std::size_t size = Read16(datagram, at + 2);
      if (at + 4 + size > end) {
        return std::nullopt;
      }
      const auto value = datagram.subspan(at + 4, size);
      if (type == kXorMappedAddress || type == kXorMappedAddressOld) {
        if (auto mapped = ReadAddress(value, true, id)) {
          return mapped;
        }
      } else if (type == kMappedAddress && !plain) {
        plain = ReadAddress(value, false, id);
      }
      at += 4 + ((size + 3u) & ~std::size_t{3});
    }
    return plain;
  }

  std::vector<SStunAnswer> RunStunCheck(
    const std::vector<std::string>& servers,
    const std::chrono::milliseconds limit,
    const std::atomic<bool>* const stop
  )
  {
    using Clock = std::chrono::steady_clock;
    struct SAsk
    {
      remote::net::SEndpoint to;
      StunTransactionId id{};
      bool resolved = false;
    };
    std::vector<SStunAnswer> answers(servers.size());
    std::vector<SAsk> asks(servers.size());
    std::random_device source;
    std::size_t waiting = 0;
    const auto deadline = Clock::now() + limit;
    // The names are looked up on a thread of their own that this one doesn't wait for past the limit or a stop: the
    // system's resolver can block for many seconds without a network, and the hosting game's stop waits for this.
    struct SLookups
    {
      std::mutex lock;
      std::condition_variable done;
      std::vector<std::expected<remote::net::SEndpoint, std::string>> found;
      bool finished = false;
    };
    const auto lookups = std::make_shared<SLookups>();
    std::thread([lookups, names = servers] {
      std::vector<std::expected<remote::net::SEndpoint, std::string>> found;
      for (const std::string& name : names) {
        found.push_back(remote::net::ResolveEndpoint(name));
      }
      std::lock_guard<std::mutex> lock(lookups->lock);
      lookups->found = std::move(found);
      lookups->finished = true;
      lookups->done.notify_all();
    }).detach();
    {
      std::unique_lock<std::mutex> lock(lookups->lock);
      while (!lookups->finished && Clock::now() < deadline && (stop == nullptr || !stop->load())) {
        lookups->done.wait_for(lock, std::chrono::milliseconds(100));
      }
      if (!lookups->finished) {
        for (SStunAnswer& answer : answers) {
          answer.error = "the name lookup took too long";
        }
        for (std::size_t i = 0; i < servers.size(); ++i) {
          answers[i].server = servers[i];
        }
        return answers;
      }
    }
    for (std::size_t i = 0; i < servers.size(); ++i) {
      answers[i].server = servers[i];
      auto& to = lookups->found[i];
      if (!to) {
        answers[i].error = to.error();
        continue;
      }
      if (!to->IsIpv4()) {
        answers[i].error = "no IPv4 address";
        continue;
      }
      asks[i].to = *to;
      asks[i].id = RandomId(source);
      asks[i].resolved = true;
      ++waiting;
    }
    remote::net::CUdpSocket socket;
    if (waiting == 0) {
      return answers;
    }
    if (auto opened = socket.Open(remote::net::SEndpoint(0u, 0u)); !opened) {
      for (std::size_t i = 0; i < servers.size(); ++i) {
        if (asks[i].resolved) {
          answers[i].error = "no socket: " + opened.error();
        }
      }
      return answers;
    }
    auto nextSend = Clock::now();
    std::array<std::uint8_t, 1500> buffer{};
    while (waiting > 0 && Clock::now() < deadline && (stop == nullptr || !stop->load())) {
      if (Clock::now() >= nextSend) {
        for (std::size_t i = 0; i < servers.size(); ++i) {
          if (asks[i].resolved && !answers[i].answered) {
            const auto request = StunBindingRequest(asks[i].id);
            (void)socket.SendTo(request.data(), request.size(), asks[i].to);
          }
        }
        nextSend = Clock::now() + std::chrono::milliseconds(500);
      }
      socket.Wait(100);
      remote::net::SEndpoint from;
      for (int size = 0; (size = socket.ReceiveFrom(buffer.data(), buffer.size(), from)) >= 0;) {
        for (std::size_t i = 0; i < servers.size(); ++i) {
          if (!asks[i].resolved || answers[i].answered || !(from == asks[i].to)) {
            continue;
          }
          const auto mapped = ParseStunBindingResponse(
            std::span<const std::uint8_t>(buffer.data(), static_cast<std::size_t>(size)), asks[i].id
          );
          if (mapped) {
            answers[i].answered = true;
            answers[i].mapped = *mapped;
            --waiting;
          }
        }
      }
    }
    for (std::size_t i = 0; i < servers.size(); ++i) {
      if (asks[i].resolved && !answers[i].answered) {
        answers[i].error = "no answer";
      }
    }
    return answers;
  }

  SHostReach DecideHostReach(
    const std::uint16_t port,
    const std::string& publicHost,
    const bool mappingOn,
    const SPortMappingResult& mapping,
    const std::vector<SStunAnswer>& stun
  )
  {
    SHostReach out;
    out.port = port;

    // The outside address the STUN servers report, when they agree and it is a public one.
    std::string seen;
    bool disagree = false;
    for (const SStunAnswer& answer : stun) {
      if (!answer.answered || ClassifyAddress(answer.mapped.host) != EAddressKind::Public) {
        continue;
      }
      if (seen.empty()) {
        seen = answer.mapped.host;
      } else if (seen != answer.mapped.host) {
        disagree = true;
      }
    }
    if (disagree) {
      seen.clear(); // several outside addresses (a provider's NAT that picks one per destination): none is listed
    }

    const EAddressKind routerKind = ClassifyAddress(mapping.externalHost);
    if (mapping.state == EPortMapping::Mapped && mapping.externalPort != 0u) {
      out.port = mapping.externalPort;
    }
    if (!publicHost.empty()) {
      out.host = publicHost;
    } else if (!seen.empty()) {
      out.host = seen;
    } else if (
      (mapping.state == EPortMapping::Mapped || mapping.state == EPortMapping::Direct) &&
      routerKind == EAddressKind::Public
    ) {
      out.host = mapping.externalHost;
    }
    out.protocol = mapping.protocol;

    switch (mapping.state) {
    case EPortMapping::Direct:
      out.reach = EHostReach::Open;
      out.cause = EReachCause::Direct;
      break;
    case EPortMapping::Mapped:
      if (routerKind == EAddressKind::CarrierGrade) {
        out.reach = EHostReach::Behind;
        out.cause = EReachCause::ForwardedCarrierNat;
      } else if (
        routerKind == EAddressKind::Private || routerKind == EAddressKind::LinkLocal ||
        (routerKind == EAddressKind::Public && !seen.empty() && seen != mapping.externalHost)
      ) {
        out.reach = EHostReach::Behind;
        out.cause = EReachCause::ForwardedDoubleNat;
      } else if (routerKind == EAddressKind::Public) {
        out.reach = EHostReach::Open;
        out.cause = EReachCause::Forwarded;
      } else {
        // The router didn't name a usable outside address (none, 0.0.0.0, IPv6): nothing to compare a second NAT with.
        out.reach = EHostReach::Unknown;
        out.cause = EReachCause::Forwarded;
      }
      break;
    case EPortMapping::Off:
      if (!mappingOn) {
        out.reach = EHostReach::Unknown;
        out.cause = EReachCause::MappingOff;
        break;
      }
      [[fallthrough]];
    case EPortMapping::Pending:
    case EPortMapping::Failed:
      // A forward made by hand works as well as the router's own: with the outside address known it is only "closed"
      // as far as the game can tell, which the text says.
      out.reach = seen.empty() ? EHostReach::Unknown : EHostReach::Closed;
      out.cause = mapping.state == EPortMapping::Pending ? EReachCause::NotYet : EReachCause::NotForwarded;
      break;
    }
    out.text = ReachText(out.cause, out.port, out.protocol);
    return out;
  }

  std::string ReachText(
    const EReachCause cause,
    const std::uint16_t port,
    const std::string& protocol
  )
  {
    const std::string p = std::to_string(port);
    switch (cause) {
    case EReachCause::Direct:
      return "this computer has a public address: players should be able to join on UDP port " + p;
    case EReachCause::Forwarded:
      return "the router forwards UDP port " + p + " (" + protocol + "): players should be able to join";
    case EReachCause::ForwardedCarrierNat:
      return "the router forwards UDP port " + p +
        ", but your provider shares one outside address between customers: players can't join; host the game on our "
        "servers instead";
    case EReachCause::ForwardedDoubleNat:
      return "the router forwards UDP port " + p +
        ", but another router stands in front of it: forward the port there too, or host the game on our servers";
    case EReachCause::NotForwarded:
      return "the router didn't open UDP port " + p +
        " by itself: unless you forwarded it to this computer, players "
        "can't join";
    case EReachCause::NotYet:
      return "the router hasn't answered yet: unless UDP port " + p +
        " is forwarded to this computer, players can't "
        "join";
    case EReachCause::MappingOff:
      return "opening the port by the game is off (net_PortMapping 0): forward UDP port " + p + " to this computer";
    case EReachCause::None:
      break;
    }
    return {};
  }
} // namespace scfa::online
