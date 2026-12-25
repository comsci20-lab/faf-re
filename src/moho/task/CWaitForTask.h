// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>
#include <cstdint>

#include "CTask.h"
#include "CTaskEvent.h"
#include "scfa/core/reflection/Reflection.h"
#include "lua/LuaObject.h"

namespace scfa
{
  class SerConstructResult;
}

namespace moho
{
  class CWaitForTask : public CTask, public InstanceCounter<CWaitForTask>
  {
  public:
    SCFA_TYPE_POOLED(
      CWaitForTask
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    /**
     * Default-constructs a wait task with empty linkage and empty Lua payload.
     */
    CWaitForTask();

    /**
     * Constructs a wait task and copies the Lua payload object to watch.
     */
    explicit CWaitForTask(const LuaPlus::LuaObject& payload);

    ~CWaitForTask() override;

    /**
     * Resolves a script event from Lua payload, registers wait-link on that
     * event, and keeps yielding while the weak-link owner slot remains active.
     */
    int Execute() override;

    /**
     * Builds a new `CWaitForTask` for an archive load and hands it back unowned; its
     * members are loaded over it afterwards.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Loads base `CTask`, wait-link weak pointer, and Lua payload object from archive.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves base `CTask`, wait-link weak pointer, and Lua payload object to archive.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    WeakPtr<STaskEventLinkage> mEventLinkRef;
    LuaPlus::LuaObject mEventObject;
  };

  class CWaitForTaskTypeInfo : public scfa::RType
  {
  public:
    ~CWaitForTaskTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Pre-registers `CWaitForTask` reflected type metadata.
   */
  void register_CWaitForTaskTypeInfo();
} // namespace moho
