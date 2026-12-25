// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SSTICommandSource.h"

#include <cstring>
#include <new>
#include <string_view>

namespace moho
{
  /**
   * Stores command-source scalar lanes, rewrites the legacy string lane into empty SSO state, then deep-copies
   * `playerName` bytes before committing `mTimeouts`.
   */
  SSTICommandSource::SSTICommandSource(
    const std::uint32_t index,
    const char* const playerName,
    const std::int32_t timeouts
  )
    : mIndex(index)
    , mName()
  {
    mName.myRes = 15U;
    mName.mySize = 0U;
    mName.bx.buf[0] = '\0';

    const std::size_t nameLength = std::strlen(playerName);
    mName.assign_owned(std::string_view(playerName, nameLength));
    mTimeouts = timeouts;
  }

  /**
   * Releases heap-backed string storage (when present) and restores empty
   * SSO lanes.
   */
  SSTICommandSource::~SSTICommandSource()
  {
    mName.tidy(true, 0U);
  }

  /**
   * Copies scalar/index lanes and rebuilds the string lane from source text.
   * Self-assignment follows binary semantics and leaves `mName` reset/recopied.
   */
  SSTICommandSource& SSTICommandSource::operator=(
    const SSTICommandSource& other
  )
  {
    mIndex = other.mIndex;
    mName.reset_and_assign(other.mName);
    mTimeouts = other.mTimeouts;
    return *this;
  }

  /**
   * Appends one source entry into the command-source vector lane.
   */
  void AppendSSTICommandSource(
    fa::vector<SSTICommandSource>& commandSources,
    const SSTICommandSource& entry
  )
  {
    commandSources.push_back(entry);
  }

  /**
   * Copy-assigns one half-open `SSTICommandSource` source range `[srcBegin,srcEnd)` into already-constructed
   * destination lanes starting at `destBegin`, returning the destination cursor one past the last written entry.
   */
  SSTICommandSource* CopyAssignCommandSourceRangeForVectorFill(
    const SSTICommandSource* const srcBegin,
    const SSTICommandSource* const srcEnd,
    SSTICommandSource* const destBegin
  )
  {
    SSTICommandSource* destCursor = destBegin;
    try {
      for (const SSTICommandSource* srcCursor = srcBegin; srcCursor != srcEnd; ++srcCursor, ++destCursor) {
        *destCursor = *srcCursor;
      }
      return destCursor;
    } catch (...) {
      for (SSTICommandSource* rollbackCursor = destBegin; rollbackCursor != destCursor; ++rollbackCursor) {
        rollbackCursor->~SSTICommandSource();
      }
      throw;
    }
  }

  /**
   * Copy-constructs one command-source vector lane out of the source vector held by a `SLaunchCommandSources` block
   * (its `mSrcs` lane).
   */
  fa::vector<SSTICommandSource>* CopyConstructCommandSourceVector(
    const fa::vector<SSTICommandSource>& src,
    fa::vector<SSTICommandSource>* const out
  )
  {
    out->release_storage_without_free();

    const std::size_t count = src.size();
    if (count != 0U) {
      // Reserve + value-construct the destination lanes, then copy-assign over
      // them from the source range.
      out->resize(count);
      (void)CopyAssignCommandSourceRangeForVectorFill(src.begin(), src.end(), out->data());
    }

    return out;
  }
} // namespace moho
