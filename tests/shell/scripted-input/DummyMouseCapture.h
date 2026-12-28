// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/SCRIPTED_INPUT.md#decisions
#pragma once

struct SDL_Window;

namespace scripted_input
{
  // Only one SDL mouse exists. The test restores its dummy driver before SDL quits.
  struct DummyMouseCapture
  {
    DummyMouseCapture();
    ~DummyMouseCapture();
    DummyMouseCapture(const DummyMouseCapture&) = delete;
    DummyMouseCapture& operator=(const DummyMouseCapture&) = delete;

    static inline unsigned takes = 0;
    static inline unsigned drops = 0;
    bool installed = false;

  private:
    bool (*previous)(SDL_Window*) = nullptr;
  };
} // namespace scripted_input
