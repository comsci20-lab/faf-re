// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"

namespace moho
{
  struct SSTICommandSource
  {
    SSTICommandSource() = default;

    /**
     * Initializes one command-source record from `(index, playerName, timeouts)`. The string lane is reset to empty SSO
     * state before copying player-name bytes, then timeout lanes are committed.
     */
    SSTICommandSource(std::uint32_t index, const char* playerName, std::int32_t timeouts);

    /**
     * Releases heap-backed string storage (when present) and restores empty
     * SSO string lanes for this command source record.
     */
    ~SSTICommandSource();

    /**
     * Reinitializes the name string lane to empty SSO state, then copies index,
     * name, and timeout values from another command-source record.
     */
    SSTICommandSource& operator=(const SSTICommandSource& other);

    std::uint32_t mIndex;
    fa::string mName;
    std::int32_t mTimeouts;
  };

  /**
   * Appends one `SSTICommandSource` entry to a command-source vector lane,
   * preserving the original capacity-fast-path behavior.
   */
  void AppendSSTICommandSource(fa::vector<SSTICommandSource>& commandSources, const SSTICommandSource& entry);

  /**
   * Copy-assigns one half-open `SSTICommandSource` range into already-constructed destination lanes, destroying written
   * entries and rethrowing on failure. Fill lane used by `CopyConstructCommandSourceVector`.
   */
  SSTICommandSource* CopyAssignCommandSourceRangeForVectorFill(
    const SSTICommandSource* srcBegin,
    const SSTICommandSource* srcEnd,
    SSTICommandSource* destBegin
  );

  /**
   * Copy-constructs one command-source vector lane from a source vector (the `mSrcs` lane of a `SLaunchCommandSources`
   * block). Used by the `Sim` constructor to seed `Sim::mCommandSources` from the launch info.
   */
  fa::vector<SSTICommandSource>*
  CopyConstructCommandSourceVector(const fa::vector<SSTICommandSource>& src, fa::vector<SSTICommandSource>* out);
} // namespace moho
