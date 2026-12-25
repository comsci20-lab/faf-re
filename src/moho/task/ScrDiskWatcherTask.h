// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "CTask.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/CDiskWatch.h"

namespace LuaPlus
{
  class LuaState;
}

namespace scfa
{
  class SerConstructResult;
  class RRef;
  class SerSaveConstructArgsResult;
} // namespace scfa

namespace moho
{
  /**
   * Registers `ScrDiskWatcherTask` reflected type descriptor.
   */
  void register_ScrDiskWatcherTaskTypeInfo();

  class ScrDiskWatcherTask : public CTask, public InstanceCounter<ScrDiskWatcherTask>
  {
  public:
    /**
     * Initializes a task that listens for disk-change events and dispatches
     * callbacks through the provided Lua state.
     */
    explicit ScrDiskWatcherTask(LuaPlus::LuaState* luaState);

    ~ScrDiskWatcherTask() override;

    /**
     * Reads the Lua state and builds a watcher task on it for an archive load, handed back unowned. Inlined into
     * `SerConstructHelper<ScrDiskWatcherTask>::Construct`.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Saves the Lua state unowned. Inlined into
     * `SerSaveConstructHelper<ScrDiskWatcherTask>::SaveConstructArgs`.
     */
    void MemberSaveConstructArgs(
      scfa::WriteArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerSaveConstructArgsResult& result
    );

    /**
     * Consumes pending disk-watch events and invokes each Lua callback found
     * in `__diskwatch` with `(resolvedPath, actionCode)`.
     */
    int Execute() override;

  public:
    static scfa::RType* sType;

  public:
    LuaPlus::LuaState* mLuaState;
    CDiskWatchListener mListener;
  };

  class ScrDiskWatcherTaskTypeInfo : public scfa::RType
  {
  public:
    ~ScrDiskWatcherTaskTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Adds reflected `CTask` base lane to `ScrDiskWatcherTask` type metadata.
     */
    static void AddBase_CTask(scfa::RType* typeInfo);
  };
} // namespace moho
