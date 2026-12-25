// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Dear ImGui's test-engine item hooks (IMGUI_ENABLE_TEST_ENGINE, imgui_internal.h), forwarded to functions a program
// sets: every item's box as ImGui adds it, and a widget's label and status. The map editor's QA tools use them (the
// click sweep and the layout check, src/editor/ui/EdUiQa.cpp); unset, the hooks do nothing, and ImGui only calls them
// while the context's TestEngineHookItems is set.

#include "imgui.h"

struct ImRect;
typedef int ImGuiItemStatusFlags;

namespace scfa::imgui_hooks
{
  using ItemAddFn = void (*)(ImGuiContext* ctx, ImGuiID id, const ImRect& bb);
  using ItemInfoFn = void (*)(ImGuiContext* ctx, ImGuiID id, const char* label, ImGuiItemStatusFlags flags);
  void SetItemHooks(ItemAddFn add, ItemInfoFn info);
} // namespace scfa::imgui_hooks
