// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/SCRIPTED_INPUT.md#decisions
// The pinned dummy driver has no CaptureMouse. Give it the same entry point as the desktop drivers.
#include "SDL_internal.h"
extern "C" {
#include "events/SDL_mouse_c.h"
}

#include "DummyMouseCapture.h"

#include <string_view>

namespace scripted_input
{
  DummyMouseCapture::DummyMouseCapture()
  {
    const auto* const driver = SDL_GetCurrentVideoDriver();
    if (!driver || std::string_view{driver} != "dummy") {
      return;
    }
    takes = drops = 0;
    auto& capture = SDL_GetMouse()->CaptureMouse;
    previous = capture;
    capture = [](SDL_Window* const window) {
      if (window) {
        ++takes;
      } else {
        ++drops;
      }
      return true;
    };
    installed = true;
  }

  DummyMouseCapture::~DummyMouseCapture()
  {
    if (installed) {
      SDL_GetMouse()->CaptureMouse = previous;
    }
  }
} // namespace scripted_input
