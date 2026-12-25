// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/thread/Condition.h"
#include "legacy/thread/Thread.h"
#include "CClientBase.h"
#include "CMessage.h"

namespace scfa
{
  class Stream;
}

namespace moho
{
  class CClientManagerImpl;

  class CReplayClient : public CClientBase
  {
  public:
    /**
     * Builds a replay-backed client (`index=0`, nickname `"Replay"`) and
     * takes ownership of the replay stream pointer from `replayStream`.
     */
    CReplayClient(CClientManagerImpl* manager, BVIntSet& commandSources, scfa::Stream*& replayStream);

    /**
     * Scalar-deleting virtual teardown entry.
     */
    ~CReplayClient() override;

    /**
     * Returns constant `0.0f`.
     */
    float GetStatusMetricA() override;

    /**
     * Returns constant `0.0f`.
     */
    float GetStatusMetricB() override;

    /**
     * Handles replay-control opcodes (`0`, `51`, `52`, `53`) and forwards
     * synthesized client messages through shared `CClientBase` processing.
     */
    void Process(CMessage& msg) override;

    /**
     * Dumps replay-client state and forwards the base debug dump.
     */
    void Debug() override;

    /**
     * Drains replay stream messages into `CClientBase::Process(...)`,
     * handles replay EOF shutdown flow, and schedules/alerts replay worker.
     */
    void Start();

    /**
     * Reads past the messages of the first `beats` beats, before the session starts: the sim resuming from a keyframe
     * already has them. An advance that reaches past `beats` is queued for what is left of it.
     */
    void SkipBeats(std::int32_t beats);

  private:
    /**
     * Non-deleting teardown body used by scalar-deleting destructor path.
     */
    void DestroyNonDeleting();

  public:
    /**
     * Worker loop that polls replay stream readiness and signals manager event.
     */
    void ReplayThread();

    scfa::Stream* mReplayStream{nullptr};
    CMessage mReplayMessage;
    std::int32_t mReplayBeat{0};
    bool mCurrentSourceAllowed{false};
    fa::thread* mReplayThread{nullptr};
    fa::condition mReplayWorkerCondition;
    bool mReplayPollRequested{false};
    bool mReplayThreadStopRequested{false};
  };

} // namespace moho
