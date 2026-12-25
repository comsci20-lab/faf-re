// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "platform/Window.h"
#include "platform/shell/event.h"

class ShellWindow;

/**
 * Fills a shell mouse event of `event`'s type from a window-system event aimed at `target`: position, buttons,
 * modifiers and wheel.
 */
void ShellFillMouseEvent(ShellMouseEvent& event, const ShellWindow& target, const platform::window::Event& source);
