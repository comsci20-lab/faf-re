// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <ostream>

// Engine addition: the `/log` file written on a thread of its own (`log_Background`).
//
// The log target flushes the stream after every message (StreamLogTarget::OnMessage), and the binary's file stream
// writes it to the file there and then, on the thread that logged. That write usually takes microseconds; when the disk
// or a virus scanner holds it, the frame waits with it (124 ms and 1.6 s measured in a frame). Here the stream keeps
// the text in memory and a writer thread puts it in the file, at once after a flush, or every 100 ms at the latest.
namespace gpg
{
  /// Engine addition: write the log file on its own thread (true, the default), or in the logging thread at every
  /// flush, as the original (false; `/logsync` at startup, console variable `log_Background`). Read at every flush.
  extern bool log_Background;

  /**
   * Opens `path` for writing (truncated, text mode as `std::ofstream` opens it) and returns a stream over it whose
   * flushes hand the text to the writer thread; null when the file can't be opened. The stream is never freed before
   * the process ends; its target owns it.
   */
  [[nodiscard]] std::ostream* OpenBackgroundLogFile(const char* path);

  /**
   * Writes what waits for the writer thread now, from the calling thread. For the crash path and the end of the
   * process; does nothing while another thread holds the text (a crash inside the logger).
   */
  void FlushBackgroundLog() noexcept;
} // namespace gpg
