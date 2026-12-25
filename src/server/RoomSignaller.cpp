// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "server/RoomSignaller.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <utility>

// Added in our engine implementation, dedicated server: see RoomSignaller.h.

namespace scfa::server
{
  using remote::net::ERoomSignal;
  using remote::net::SRoomSignal;

  bool SameMap(
    const std::string& a,
    const std::string& b
  )
  {
    return std::ranges::equal(a, b, [](const unsigned char x, const unsigned char y) {
      return std::tolower(x) == std::tolower(y);
    });
  }

  namespace
  {
    [[nodiscard]] std::string SpotsText(
      const SMapFacts& map
    )
    {
      return map.name + " has " + std::to_string(map.startSpots) +
        (map.startSpots == 1 ? " start spot" : " start spots");
    }
  } // namespace

  std::string CheckMap(
    const SLaunchFacts& requested,
    const SLaunchFacts& match
  )
  {
    if (SameMap(requested.scenario, match.scenario)) {
      return {};
    }
    if (!requested.map) {
      return "this game stays on the map it was opened on (" + match.scenario + ")";
    }
    const SMapFacts& map = *requested.map;
    if (!map.found) {
      return "the server doesn't have the map " + map.name + ", or can't read it";
    }
    if (map.type != "skirmish") {
      return map.name + " isn't a skirmish map";
    }
    if (map.startSpots < requested.lastSlot) {
      return SpotsText(map) + ", and somebody is in slot " + std::to_string(requested.lastSlot);
    }
    if (map.startSpots < match.minHumans) {
      return SpotsText(map) + ", and the game needs at least " + std::to_string(match.minHumans) + " players";
    }
    return {};
  }

  std::string SpotsNotice(
    const SMapFacts& map,
    const std::size_t inLobby
  )
  {
    if (inLobby <= static_cast<std::size_t>(map.startSpots)) {
      return {};
    }
    return SpotsText(map) + " for the " + std::to_string(inLobby) +
      " players in the lobby; whoever has no slot at the launch is out of the game";
  }

  std::string CheckLaunch(
    const SLaunchFacts& requested,
    const SLaunchFacts& match
  )
  {
    if (std::string why = CheckMap(requested, match); !why.empty()) {
      return why;
    }
    std::vector<std::int32_t> asked = requested.humans;
    std::vector<std::int32_t> seats = match.humans;
    std::sort(asked.begin(), asked.end());
    std::sort(seats.begin(), seats.end());
    const auto uidList = [](const std::vector<std::int32_t>& uids) {
      std::string text;
      for (const std::int32_t uid : uids) {
        text += (text.empty() ? "" : ", ") + std::to_string(uid);
      }
      return text;
    };
    std::vector<std::int32_t> strangers; // in the launch's slots, not seated in the match (or seated twice)
    std::vector<std::int32_t> missing;   // seated in the match, not in the launch's slots
    std::set_difference(asked.begin(), asked.end(), seats.begin(), seats.end(), std::back_inserter(strangers));
    std::set_difference(seats.begin(), seats.end(), asked.begin(), asked.end(), std::back_inserter(missing));
    if (!strangers.empty()) {
      return "the players in the slots aren't the match's (not in the match: uid " + uidList(strangers) + ")";
    }
    // The map's slots decide, not the seats the match was made with: a launch may leave seats empty, down to
    // MatchRules.MinPlayers (one player without it).
    if (const int least = std::max(match.minHumans, 1); static_cast<int>(asked.size()) < least) {
      return "the players in the slots aren't enough: " + std::to_string(asked.size()) + " for at least " +
        std::to_string(least) + (missing.empty() ? "" : " (not in the slots: uid " + uidList(missing) + ")");
    }
    if (requested.gameMods > 0 && !match.allowSimMods) {
      return "a dedicated server runs no sim mods";
    }
    return {};
  }

  CRoomSignaller::CRoomSignaller(
    std::string scenario,
    const std::uint8_t flags
  )
    : mScenario(std::move(scenario))
    , mFlags(flags)
  {}

  void CRoomSignaller::SetScenario(
    std::string scenario
  )
  {
    mScenario = std::move(scenario);
  }

  void CRoomSignaller::AddParticipant(
    const std::int32_t uid,
    std::string name
  )
  {
    if (uid > 0 && Find(uid) == nullptr) {
      mParticipants.push_back(SParticipant{uid, std::move(name)});
    }
  }

  CRoomSignaller::SParticipant* CRoomSignaller::Find(
    const std::int32_t uid
  ) noexcept
  {
    const auto found = std::find_if(mParticipants.begin(), mParticipants.end(), [uid](const SParticipant& p) {
      return p.uid == uid;
    });
    return found == mParticipants.end() ? nullptr : &*found;
  }

  std::int32_t CRoomSignaller::Host() const noexcept
  {
    return mParticipants.empty() || mHostLeft ? 0 : mParticipants[mHost].uid;
  }

  std::size_t CRoomSignaller::InLobby() const noexcept
  {
    return static_cast<std::size_t>(
      std::count_if(mParticipants.begin(), mParticipants.end(), [](const SParticipant& p) {
      return p.lobbied && !p.left;
    })
    );
  }

  std::vector<std::int32_t> CRoomSignaller::InLobbyUids() const
  {
    std::vector<std::int32_t> uids;
    for (const SParticipant& p : mParticipants) {
      if (p.lobbied && !p.left) {
        uids.push_back(p.uid);
      }
    }
    return uids;
  }

  void CRoomSignaller::Push(
    std::vector<SOutgoing>& out,
    const std::int32_t to,
    const SRoomSignal& signal
  )
  {
    out.push_back(SOutgoing{to, remote::net::EncodeRoomSignal(signal)});
  }

  void CRoomSignaller::GiveRole(
    SParticipant& participant,
    std::vector<SOutgoing>& out
  )
  {
    SParticipant& host = mParticipants[mHost];
    participant.lobbied = true;
    if (&participant == &host) {
      Push(out, host.uid, SRoomSignal{ERoomSignal::Host, mFlags, 0, host.name, mScenario});
      return;
    }
    // The host first learns whom to accept, then the joiner learns whom to join: its `Join` reaches the host after.
    Push(out, host.uid, SRoomSignal{ERoomSignal::ConnectToPeer, 0, participant.uid, participant.name, {}});
    Push(out, participant.uid, SRoomSignal{ERoomSignal::Join, mFlags, host.uid, participant.name, host.name});
    for (const SParticipant& other : mParticipants) {
      if (&other == &host || &other == &participant || !other.lobbied || other.left) {
        continue;
      }
      Push(out, other.uid, SRoomSignal{ERoomSignal::ConnectToPeer, 0, participant.uid, participant.name, {}});
      Push(out, participant.uid, SRoomSignal{ERoomSignal::ConnectToPeer, 0, other.uid, other.name, {}});
    }
  }

  void CRoomSignaller::GiveRoles(
    std::vector<SOutgoing>& out
  )
  {
    SParticipant& host = mParticipants[mHost];
    if (!host.in || host.left || host.away) {
      return; // the roles wait for the host
    }
    if (!host.lobbied) {
      GiveRole(host, out);
    }
    for (SParticipant& other : mParticipants) {
      if (&other != &host && other.in && !other.left && !other.away && !other.lobbied) {
        GiveRole(other, out);
      }
    }
  }

  void CRoomSignaller::Succeed(
    std::vector<SOutgoing>& out
  )
  {
    // The next in the match's order after the host who hasn't left: one whose channel is up, else one still to come,
    // else one that is away too (whose roles then wait for it to be heard again).
    const std::size_t count = mParticipants.size();
    std::size_t next = count;
    for (int pass = 0; pass < 3 && next == count; ++pass) {
      for (std::size_t step = 1; step < count && next == count; ++step) {
        const SParticipant& candidate = mParticipants[(mHost + step) % count];
        const bool fits = pass == 0 ? candidate.in && !candidate.away : pass == 1 ? !candidate.away : true;
        if (!candidate.left && fits) {
          next = (mHost + step) % count;
        }
      }
    }
    if (next == count) {
      // Nobody to take over: a host that's only away may still come back; one that left ends the lobby.
      mHostLeft = mParticipants[mHost].left;
      return;
    }
    mHost = next;
    ++mSuccessions;
    // Every lobby was the old host's: each participant starts its own again from its new role.
    for (SParticipant& participant : mParticipants) {
      participant.lobbied = false;
    }
    GiveRoles(out);
  }

  void CRoomSignaller::OnJoined(
    const std::int32_t uid,
    std::vector<SOutgoing>& out
  )
  {
    SParticipant* const participant = Find(uid);
    if (participant == nullptr || mHostLeft) {
      return;
    }
    if (participant->left) {
      // Back after leaving the lobby or being turned away by its host: a joiner as any other (a host who left was
      // succeeded, and the one hosting now stays host).
      participant->left = false;
      participant->in = false;
      participant->away = false;
      participant->lobbied = false;
    }
    if (participant->in) {
      return;
    }
    participant->in = true;
    if (mHostLeft) {
      return;
    }
    const SParticipant& host = mParticipants[mHost];
    if (host.away) {
      Succeed(out); // a host gone quiet that nobody could take over from until now
      return;
    }
    if (IsHost(*participant)) {
      GiveRoles(out);
    } else if (host.lobbied) {
      GiveRole(*participant, out);
    }
    // Otherwise its role waits for the host.
  }

  void CRoomSignaller::OnLeft(
    const std::int32_t uid,
    std::vector<SOutgoing>& out
  )
  {
    SParticipant* const participant = Find(uid);
    if (participant == nullptr || participant->left) {
      return;
    }
    const bool hadRole = participant->lobbied;
    participant->left = true;
    participant->lobbied = false;
    if (IsHost(*participant)) {
      Succeed(out); // the new roles replace the old host's lobby: no `DisconnectFromPeer` for it
      return;
    }
    if (!hadRole) {
      return;
    }
    for (const SParticipant& other : mParticipants) {
      if (&other != participant && other.lobbied && !other.left) {
        Push(out, other.uid, SRoomSignal{ERoomSignal::DisconnectFromPeer, 0, uid, participant->name, {}});
      }
    }
  }

  void CRoomSignaller::OnAway(
    const std::int32_t uid,
    std::vector<SOutgoing>& out
  )
  {
    SParticipant* const participant = Find(uid);
    if (participant == nullptr || participant->left || participant->away) {
      return;
    }
    participant->away = true;
    if (IsHost(*participant) && !mHostLeft) {
      Succeed(out);
    }
  }

  void CRoomSignaller::OnBack(
    const std::int32_t uid,
    std::vector<SOutgoing>& out
  )
  {
    SParticipant* const participant = Find(uid);
    if (participant == nullptr || participant->left || !participant->away) {
      return;
    }
    participant->away = false;
    if (mHostLeft) {
      return;
    }
    const SParticipant& host = mParticipants[mHost];
    if (host.away) {
      Succeed(out); // the host went quiet while nobody could take over: this one can
      return;
    }
    if (participant->lobbied || !participant->in) {
      return; // its role is still the current host's, or it isn't in yet
    }
    if (IsHost(*participant)) {
      GiveRoles(out);
    } else if (host.lobbied) {
      GiveRole(*participant, out); // roles went out while it was away: the old host joins the new one
    }
  }
} // namespace scfa::server
