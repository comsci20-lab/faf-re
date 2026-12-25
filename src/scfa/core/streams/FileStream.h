// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <stdexcept>
#include <string>

#include "MemBufferStream.h"
#include "platform/Platform.h"
#include "Stream.h"

namespace scfa
{
  class FileStream : public Stream
  {
  public:
    class IOError : public std::runtime_error
    {
    public:
      /**
       * Builds a runtime_error payload from a Win32/system error code and stores that code in `mMsg`.
       */
      explicit IOError(DWORD messageId);

      /**
       * Copy-constructs IOError by cloning runtime_error payload and cached
       * Win32 error code lane.
       */
      IOError(const IOError& other);

      /**
       * Destroys IOError runtime_error payload.
       */
      ~IOError() noexcept override;

      DWORD mMsg{0};

    private:
      /**
       * Formats a Win32 error id to UTF-8 text and falls back to
       * `"Unknown error 0x%08x"` when system message lookup fails.
       */
      static std::string BuildMessage(DWORD messageId);
    };

    ~FileStream() override;

    /**
     * Added in our engine implementation: an `attributes` bit that adds FILE_SHARE_DELETE to the
     * share mode (bits 3-4).
     */
    static constexpr unsigned int kShareDeleteAttribute = 0x40U;

    /**
     * Constructs FileStream with a freshly allocated internal `MemBuffer<char>` and opens the file.
     */
    FileStream(const char* filename, Mode accessKind, unsigned int attributes, int buffSize);

    /**
     * Constructs FileStream from a caller-provided `MemBuffer<char>` view and opens the file.
     */
    FileStream(const char* filename, Mode accessKind, unsigned int attributes, const MemBuffer<char>& buffer);

    /**
     * Returns current logical stream position adjusted by unread/read-buffer and pending-write windows.
     */
    std::uint64_t VirtTell(Mode mode) override;

    /**
     * Flushes pending write bytes, seeks by origin/mode with read-window compensation, and clears local windows.
     */
    std::uint64_t VirtSeek(Mode mode, SeekOrigin orig, std::int64_t pos) override;

    /**
     * Reads up to `len` bytes using inline read window first, then refill/direct OS reads through DoRead.
     */
    size_t VirtRead(char* buf, size_t len) override;

    /**
     * Checks end-of-stream by consuming buffered bytes first and issuing one refill read when empty.
     */
    bool VirtAtEnd() override;

    /**
     * Writes bytes through inline write window and flushes/direct-writes when needed.
     */
    void VirtWrite(const char* data, size_t size) override;

    /**
     * Flushes any pending write-window bytes to the backing file handle.
     */
    void VirtFlush() override;

    /**
     * Closes requested read/write lanes, releases the OS handle, and resets owned memory buffer state.
     */
    void VirtClose(Mode mode) override;

  private:
    /**
     * Converts UTF-8 path to wide string, opens file handle with attribute-driven Win32 flags, and stores access mode.
     */
    void DoOpen(const char* file, Mode accessKind, unsigned int attributes);

    /**
     * Flushes pending read-window offset compensation and writes bytes to the file handle.
     */
    void DoWrite(const void* buffer, size_t bytes);

    /**
     * Flushes pending write window if needed, then reads bytes from file handle into caller buffer.
     */
    size_t DoRead(void* buffer, size_t bytes);

  public:
    HANDLE mHandle{INVALID_HANDLE_VALUE};
    Mode mAccessKind{ModeNone};
    MemBuffer<char> mBuff{};
  };
} // namespace scfa
