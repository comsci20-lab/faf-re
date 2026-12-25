// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "server/RecoveryFeed.h"

#include <algorithm>
#include <string_view>
#include <utility>

#include "scfa/core/streams/BinaryReader.h"
#include "scfa/core/streams/MemBufferStream.h"
#include "moho/net/CMessageStream.h"
#include "moho/net/ECmdStreamOp.h"

namespace scfa::server
{
  std::expected<SRecordedOptions, std::string> ReadRecordedOptions(
    const std::uint8_t* const replay,
    const std::size_t size
  )
  {
    scfa::MemBufferStream input{static_cast<unsigned int>(std::max<std::size_t>(size, 1u))};
    input.Write(reinterpret_cast<const char*>(replay), size);
    SRecordedOptions options;
    try {
      // As `VCR_SetupReplaySessionFromStream` reads it.
      scfa::BinaryReader reader(&input);
      fa::string text;
      reader.ReadString(&text); // the build
      reader.ReadString(&text); // "\r\n"
      char banner[14]{};
      reader.Read(banner, 13);
      if (std::string_view(banner, 13) != "Replay v1.9\r\n") {
        return std::unexpected("it isn't a replay");
      }
      reader.ReadString(&text);               // the map
      reader.ReadString(&text);               // "\r\n"
      reader.ReadLengthPrefixedString(&text); // the sim mods
      reader.ReadLengthPrefixedString(&text);
      options.scenarioInfo.assign(text.data(), text.size());
      std::uint8_t sourceCount = 0;
      reader.ReadExact(sourceCount);
      for (std::uint32_t i = 0; i < sourceCount; ++i) {
        reader.ReadString(&text);
        std::int32_t timeouts = 0;
        reader.ReadExact(timeouts);
      }
      std::uint8_t cheats = 0;
      reader.ReadExact(cheats);
      options.cheatsEnabled = cheats != 0;
    } catch (const std::exception& error) {
      return std::unexpected(std::string("its header can't be read (") + error.what() + ")");
    }
    return options;
  }

  std::expected<std::unique_ptr<CRecoveryFeed>, std::string> CRecoveryFeed::Parse(
    const std::uint8_t* const stream,
    const std::size_t size,
    const std::int32_t resumeBeat,
    const std::vector<std::uint32_t>& seatSources,
    const std::int32_t serverSource
  )
  {
    std::unique_ptr<CRecoveryFeed> feed(new CRecoveryFeed());
    feed->mResumeBeat = resumeBeat;
    feed->mSeatSources = seatSources;
    feed->mOps.resize(seatSources.size());
    feed->mNext.resize(seatSources.size(), 0u);
    feed->mDone.resize(seatSources.size(), false);

    scfa::MemBufferStream input{static_cast<unsigned int>(std::max<std::size_t>(size, 1u))};
    input.Write(reinterpret_cast<const char*>(stream), size);

    // As `CReplayClient::Start` reads a recording: a source is named when it changes.
    std::int32_t beat = 0;
    std::size_t offset = 0;
    bool resumed = resumeBeat <= 0;
    std::size_t seat = seatSources.size();
    bool fromServer = false;
    std::vector<std::vector<SOp>> pending(seatSources.size()); // ops of the beat being read, kept once it's whole
    std::vector<SOp> serverPending;
    moho::CMessage message;
    while (message.Read(&input)) {
      const auto wireSize = static_cast<std::size_t>(message.GetSize());
      if (wireSize < 3u || offset + wireSize > size) {
        break;
      }
      offset += wireSize;
      moho::CMessageStream body(message, moho::CMessageStream::Access::kReadOnly);
      scfa::BinaryReader reader(&body);
      const std::uint8_t type = message.GetType().raw();
      if (type == static_cast<std::uint8_t>(moho::ECmdStreamOp::CMDST_Advance)) {
        std::int32_t beats = 0;
        reader.ReadExact(beats);
        beat += beats;
        if (!resumed && beat >= resumeBeat) {
          resumed = true;
          feed->mResumeOffset = offset;
        }
        for (std::size_t index = 0; index < pending.size(); ++index) {
          for (SOp& op : pending[index]) {
            feed->mOps[index].push_back(std::move(op));
          }
          pending[index].clear();
        }
        for (SOp& op : serverPending) {
          feed->mServerOps.push_back(std::move(op));
        }
        serverPending.clear();
      } else if (type == static_cast<std::uint8_t>(moho::ECmdStreamOp::CMDST_SetCommandSource)) {
        std::uint8_t source = 0xFFu;
        if (message.GetMessageSize() >= 1) {
          reader.ReadExact(source);
        }
        const auto found = std::find(seatSources.begin(), seatSources.end(), static_cast<std::uint32_t>(source));
        seat = found != seatSources.end() ? static_cast<std::size_t>(found - seatSources.begin()) : seatSources.size();
        fromServer = serverSource >= 0 && source == static_cast<std::uint32_t>(serverSource);
      } else if (type == static_cast<std::uint8_t>(moho::ECmdStreamOp::CMDST_EndGame)) {
        // The game was over: its server stopped after it, and there is nothing to go on with.
        return std::unexpected("the game had ended (its replay records the end at beat " + std::to_string(beat) + ")");
      } else if (
        resumed && fromServer &&
        (type == static_cast<std::uint8_t>(moho::ECmdStreamOp::CMDST_RequestPause) ||
         type == static_cast<std::uint8_t>(moho::ECmdStreamOp::CMDST_Resume) ||
         type == static_cast<std::uint8_t>(moho::ECmdStreamOp::CMDST_SingleStep))
      ) {
        // The server's own pauses (an operator's, or while a player was away): a paused sim doesn't tick its beats,
        // so they are played again too. Its checksums are the new server's own.
        serverPending.push_back(SOp{beat, message});
      } else if (
        resumed && seat < seatSources.size() &&
        type != static_cast<std::uint8_t>(moho::ECmdStreamOp::CMDST_VerifyChecksum)
      ) {
        pending[seat].push_back(SOp{beat, message});
      }
      message.Clear();
    }
    if (!resumed) {
      return std::unexpected(
        "the replay holds " + std::to_string(beat) + " beats, not the " + std::to_string(resumeBeat) +
        " the save starts after"
      );
    }
    // Ops after the last Advance (a beat the stop cut off) were never kept: they didn't reach the sim as a whole beat.
    feed->mLastBeat = std::max(resumeBeat, beat);
    for (SOp& op : feed->mServerOps) {
      const std::uint8_t type = op.message.GetType().raw();
      if (type == static_cast<std::uint8_t>(moho::ECmdStreamOp::CMDST_RequestPause)) {
        feed->mEndsPausedByServer = true;
      } else if (type == static_cast<std::uint8_t>(moho::ECmdStreamOp::CMDST_Resume)) {
        feed->mEndsPausedByServer = false;
      }
    }
    return feed;
  }

  std::size_t CRecoveryFeed::OpCount() const noexcept
  {
    std::size_t count = 0;
    for (const std::vector<SOp>& ops : mOps) {
      count += ops.size();
    }
    return count;
  }

  void CRecoveryFeed::Deliver(
    remote::CServerClient& seat,
    const std::int32_t queuedBeat
  )
  {
    const auto found = std::find(mSeatSources.begin(), mSeatSources.end(), seat.mCommandSourceId);
    if (found == mSeatSources.end()) {
      return;
    }
    const auto index = static_cast<std::size_t>(found - mSeatSources.begin());
    if (mBase < 0) {
      mBase = queuedBeat;
    }
    // The queued beat as the recording counts: the restored sim's first beat is the one after `mResumeBeat`.
    const std::int32_t recorded = mResumeBeat + (queuedBeat - mBase);
    std::vector<SOp>& ops = mOps[index];
    std::size_t& next = mNext[index];
    for (; next < ops.size() && ops[next].beat <= recorded; ++next) {
      moho::CMessage& message = ops[next].message;
      if (seat.mEjectPending) {
        continue;
      }
      if (message.GetType().raw() == static_cast<std::uint8_t>(moho::ECmdStreamOp::CMDST_CommandSourceTerminated)) {
        seat.Eject();
        mEjected.fetch_add(1u, std::memory_order_relaxed);
        continue;
      }
      seat.AppendFromServer(message);
      mDelivered.fetch_add(1u, std::memory_order_relaxed);
    }
    // The server's own pauses go in with the first seat that queues their beat, under its source: the sim pauses on
    // the same beat; only who it says paused differs.
    for (; !seat.mEjectPending && mServerNext < mServerOps.size() && mServerOps[mServerNext].beat <= recorded;
         ++mServerNext) {
      seat.AppendFromServer(mServerOps[mServerNext].message);
      mServerDelivered.fetch_add(1u, std::memory_order_relaxed);
    }
    // The last recorded beat's ops went in above (they come before its Advance: recorded beat mLastBeat - 1). An
    // ejected seat queues no more beats (CServerClient::Process stops at mEjectPending): it is done here too.
    if (!mDone[index] && (recorded + 1 >= mLastBeat || seat.mEjectPending)) {
      mDone[index] = true;
      mSeatsDone.fetch_add(1u, std::memory_order_release);
    }
  }

  std::string CRecoveryFeed::Report() const
  {
    return std::to_string(BeatsToPlay()) + " beats replayed from beat " + std::to_string(mResumeBeat) + ", " +
      std::to_string(mDelivered.load()) + " of " + std::to_string(OpCount()) + " commands, " +
      std::to_string(mEjected.load()) + " seats ended as recorded, " + std::to_string(mServerDelivered.load()) +
      " of " + std::to_string(mServerOps.size()) + " server pauses and resumes";
  }
} // namespace scfa::server
