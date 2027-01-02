// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// A file without a name for tests that save and load: gone when its last owner is.

#include <cerrno>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>

namespace scfa::test
{
  using OpenFile = std::FILE* (*)();

  /**
   * Never null: a test without its file ends here and says why, before an archive or a read gets no file.
   */
  [[nodiscard]] inline std::shared_ptr<std::FILE> TemporaryFile(
    const OpenFile open = &std::tmpfile
  )
  {
    std::FILE* const file = open();
    if (file == nullptr) {
      throw std::runtime_error("no temporary file: " + std::generic_category().message(errno));
    }
    return {file, [](std::FILE* const opened) {
      std::fclose(opened);
    }};
  }
} // namespace scfa::test
