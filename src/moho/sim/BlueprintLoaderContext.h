// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace moho
{
  class RRuleGameRulesImpl;
  struct CBackgroundTaskControl;

  /**
   * Holds, per thread, the context the blueprint Lua scripts run under: the
   * rules object they register into and the background-task control they report
   * progress to.
   *
   * There is no size assert: the record is a linker-built block shared with
   * every other thread-local, not a standalone type.
   */
  struct SBlueprintLoaderContext
  {
    RRuleGameRulesImpl* mRules = nullptr;
    CBackgroundTaskControl* mInitHandler = nullptr;
  };

  /**
   * Returns the calling thread's blueprint-loader context. Threads that are not
   * loading blueprints see a zeroed one.
   */
  [[nodiscard]] SBlueprintLoaderContext& BlueprintLoaderContext() noexcept;

  /**
   * Publishes a blueprint-loader context for the calling thread and withdraws it
   * again when the load leaves scope, so an error thrown out of a blueprint
   * script cannot leave a dangling rules pointer behind for the next load.
   */
  class BlueprintLoaderContextScope
  {
  public:
    BlueprintLoaderContextScope(RRuleGameRulesImpl* rules, CBackgroundTaskControl* initHandler) noexcept;
    ~BlueprintLoaderContextScope();

    BlueprintLoaderContextScope(const BlueprintLoaderContextScope&) = delete;
    BlueprintLoaderContextScope& operator=(const BlueprintLoaderContextScope&) = delete;
  };
} // namespace moho
