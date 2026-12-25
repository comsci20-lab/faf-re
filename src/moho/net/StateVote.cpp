// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #723): the vote of the simulating players on the game's state.

#include "moho/net/StateVote.h"

#include <algorithm>

namespace moho
{
  const char* StateVoteText(
    const EStateVote outcome
  ) noexcept
  {
    switch (outcome) {
    case EStateVote::Agreed:
      return "every simulating player holds the same state";
    case EStateVote::MajorityOurs:
      return "most simulating players hold this player's state";
    case EStateVote::Outvoted:
      return "most simulating players hold another state than this player";
    case EStateVote::NoMajority:
      return "no state is held by most simulating players";
    }
    return "";
  }

  void CStateVote::SetVoters(
    const std::span<const std::int32_t> sources
  )
  {
    mVoters.assign(sources.begin(), sources.end());
    std::ranges::sort(mVoters);
    mVoters.erase(std::ranges::unique(mVoters).begin(), mVoters.end());
    mOn = mVoters.size() >= 3u;
    mBeats.clear();
  }

  bool CStateVote::IsVoter(
    const std::int32_t source
  ) const noexcept
  {
    return std::ranges::find(mVoters, source) != mVoters.end();
  }

  bool CStateVote::Complete(
    const SBeat& beat
  ) const
  {
    return std::ranges::all_of(mVoters, [&beat](const std::int32_t voter) {
      return std::ranges::any_of(beat.reports, [voter](const SStateReport& report) {
        return report.source == voter;
      });
    });
  }

  SStateVoteResult CStateVote::Settle(
    const std::int32_t beat,
    const SBeat& entry
  )
  {
    SStateVoteResult result;
    result.beat = beat;
    result.ours = entry.ours;
    result.reports = entry.reports.size();
    const SStateHash* most = nullptr;
    for (const SStateReport& report : entry.reports) {
      const std::size_t same =
        static_cast<std::size_t>(std::ranges::count_if(entry.reports, [&report](const SStateReport& other) {
        return other.hash == report.hash;
      }));
      if (same > result.majority) {
        result.majority = same;
        most = &report.hash;
      }
      if (report.hash != entry.ours) {
        result.differing.push_back(report);
      }
    }
    if (result.differing.empty()) {
      result.outcome = EStateVote::Agreed;
    } else if (most == nullptr || result.majority * 2u <= result.reports) {
      result.outcome = EStateVote::NoMajority;
    } else {
      result.outcome = *most == entry.ours ? EStateVote::MajorityOurs : EStateVote::Outvoted;
    }
    return result;
  }

  void CStateVote::SettleComplete(
    std::vector<SStateVoteResult>& settled
  )
  {
    const std::int32_t newest = mBeats.empty() ? 0 : mBeats.rbegin()->first;
    for (auto it = mBeats.begin(); it != mBeats.end();) {
      if (Complete(it->second) || it->first + kSettleAfterBeats < newest) {
        settled.push_back(Settle(it->first, it->second));
        it = mBeats.erase(it);
      } else {
        ++it;
      }
    }
  }

  void CStateVote::Note(
    const std::int32_t beat,
    const std::int32_t source,
    const SStateHash& reported,
    const SStateHash& ours,
    std::vector<SStateVoteResult>& settled
  )
  {
    if (!mOn || !IsVoter(source)) {
      return;
    }
    SBeat& entry = mBeats[beat];
    entry.ours = ours;
    const auto earlier = std::ranges::find_if(entry.reports, [source](const SStateReport& report) {
      return report.source == source;
    });
    if (earlier == entry.reports.end()) {
      entry.reports.push_back(SStateReport{source, reported});
    }
    SettleComplete(settled);
  }

  void CStateVote::VoterLeft(
    const std::int32_t source,
    std::vector<SStateVoteResult>& settled
  )
  {
    if (!mOn || std::erase(mVoters, source) == 0u) {
      return;
    }
    SettleComplete(settled);
  }
} // namespace moho
