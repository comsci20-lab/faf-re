// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "PipeStream.h"
#include "Stream.h"
#include <zlib.h>

namespace scfa
{
  enum EFilterOperation
  {
    FLOP_Inflate = 0,
    FLOP_Deflate = 1,
  };

  class ZLibOutputFilterStream : public Stream
  {
  public:
    /**
     * Closes send/receive lanes with no-throw semantics, finalizes inflate/deflate state, then tears down Stream base.
     */
    ~ZLibOutputFilterStream() override;

    /**
     * Rejects closed stream writes, drains pending inline bytes, then sends caller data through zlib pump.
     */
    void VirtWrite(const char* data, size_t size) override;

    /**
     * Rejects closed stream flushes, pumps buffered bytes with `Z_SYNC_FLUSH`, then resets inline write head.
     */
    void VirtFlush() override;

    /**
     * On send close, pumps buffered bytes with `Z_FINISH`, validates inflate-end state, then marks stream closed.
     */
    void VirtClose(Mode mode) override;

    /**
     * Initializes zlib stream state for inflate/deflate mode and configures the 1024-byte inline write buffer.
     */
    ZLibOutputFilterStream(PipeStream* str, EFilterOperation operation);

  private:
    /**
     * Feeds input into inflate/deflate, forwards produced chunks to `mPipeStream`, and tracks stream-end/error lanes.
     */
    void DoWrite(const char* data, size_t len, int flush);

  public:
    PipeStream* mPipeStream{nullptr};
    int mOperation{Z_OK};
    z_stream mZStream{};
    char mBuff[1024]{};
    bool mEnded{false};
    bool mClosed{false};
  };
} // namespace scfa
