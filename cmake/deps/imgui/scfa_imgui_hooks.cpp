// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Dear ImGui's test-engine hooks for scfa_imgui_core (built with IMGUI_ENABLE_TEST_ENGINE): they forward to what a program
// set with scfa::imgui_hooks::SetItemHooks, and do nothing otherwise. See scfa_imgui_hooks.h.

#include "scfa_imgui_hooks.h"

#include "imgui_internal.h"

namespace
{
  scfa::imgui_hooks::ItemAddFn gAdd = nullptr;
  scfa::imgui_hooks::ItemInfoFn gInfo = nullptr;
} // namespace

namespace scfa::imgui_hooks
{
  void SetItemHooks(
    const ItemAddFn add,
    const ItemInfoFn info
  )
  {
    gAdd = add;
    gInfo = info;
  }
} // namespace scfa::imgui_hooks

void ImGuiTestEngineHook_ItemAdd(
  ImGuiContext* ctx,
  ImGuiID id,
  const ImRect& bb,
  const ImGuiLastItemData* /*item_data*/
)
{
  if (gAdd != nullptr) {
    gAdd(ctx, id, bb);
  }
}

void ImGuiTestEngineHook_ItemInfo(
  ImGuiContext* ctx,
  ImGuiID id,
  const char* label,
  ImGuiItemStatusFlags flags
)
{
  if (gInfo != nullptr) {
    gInfo(ctx, id, label, flags);
  }
}

void ImGuiTestEngineHook_Log(
  ImGuiContext* /*ctx*/,
  const char* /*fmt*/,
  ...
)
{
}

const char* ImGuiTestEngine_FindItemDebugLabel(
  ImGuiContext* /*ctx*/,
  ImGuiID /*id*/
)
{
  return nullptr;
}
