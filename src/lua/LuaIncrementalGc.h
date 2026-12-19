// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include "lua/LuaRuntimeTypes.h"

namespace moho
{
  /// The live runtime flag: the collector role of a VM is decided from this
  /// value when the VM is created. False until `CaptureIncrementalGcStartupSetting`
  /// runs, which only the game does, so headless and the server keep the
  /// shipped collector.
  extern bool lua_IncrementalGC;

  /// The configured value of the `lua_IncrementalGC` convar. The convar is
  /// bound to this variable, so a user-side change only moves the setting;
  /// the live flag is refreshed by `CaptureIncrementalGcStartupSetting`.
  extern bool lua_IncrementalGCSetting;

  /// Added in our engine implementation (`lua_GcPrefetch`): the shipped collector's table
  /// traversal and sweep ask for the objects a few slots ahead before they reach them. The same
  /// marks, frees and order.
  extern bool lua_GcPrefetch;

  /// Added in our engine implementation (`lua_GcSweepShadow`): a serial sweep of the main
  /// object list keeps the addresses of the objects that survive it, in list order, and the
  /// next serial sweep asks for the object 16 places ahead from that copy instead of only the
  /// next one. The walk still follows the list's own links, so the frees and their order are
  /// the same.
  extern bool lua_GcSweepShadow;

  /// Added in our engine implementation (`lua_GcSweepLanes`, 64-bit): the parallel sweep's classification
  /// (`lua_ParallelSweep`, and the userdata separation of `lua_ParallelMark`) walks N list chunks per job
  /// in turn, one object of each, so the cache misses of the chunks overlap instead of following one chain
  /// (0: one at a time; N: N, at most 32; -1: the chunks shared evenly over the pool's threads). Every
  /// chunk is still walked in list order into its own records: the same frees in the same order.
  extern int lua_GcSweepLanes;

  /// Added in our engine implementation (`lua_GcSweepLanesPrefetch`, with lua_GcSweepLanes): a lane
  /// also asks for its next object as it steps to it.
  extern bool lua_GcSweepLanesPrefetch;

  /// Added in our engine implementation (`lua_GcRootPrefetch`): the walk over the root LuaState's
  /// LuaObjects (serial and parallel mark) asks for the object held 6 nodes ahead along the list; the
  /// walk itself follows the list, so it marks the same in the same order.
  extern bool lua_GcRootPrefetch;

  /// Added in our engine implementation (`lua_GcMarkBatch`): a parallel mark participant takes up
  /// to N gray objects off its stack at once and asks for their slot arrays together before
  /// traversing them (0/1: one at a time). The parallel mark's order is free already; the marked
  /// set is the same.
  extern int lua_GcMarkBatch;

  /// Added in our engine implementation (`lua_GcReplayKernel`, with lua_GcCleanLists, x64): the serial
  /// mark's replay of a table's recorded edges tests and sets the marks inline with the bitmap in
  /// locals instead of a call per edge; the same marks and gray pushes in the same order.
  extern bool lua_GcReplayKernel;

  /// Added in our engine implementation, debugging aid (`lua_GcCheck`, default off): every sim
  /// collection is compared with a separate reference walk of the heap, object by object
  /// (LuaGcReference.inl).
  extern bool lua_GcCheck;

  /// Added in our engine implementation (`lua_GcSideMarks`, x64): a serial sim collection keeps
  /// its marks in a bitmap beside the heap rather than in the objects (LuaGcSideMarks.inl). The
  /// same marks and frees.
  extern bool lua_GcSideMarks;

  /// Added in our engine implementation (`lua_GcCleanLists`, with `lua_GcSideMarks`): a table
  /// not written since its last traversal is traversed from a list of what that traversal did
  /// (LuaGcSideMarks.inl). `lua_GcCleanListsCheck` compares every list with the table's slots.
  extern bool lua_GcCleanLists;
  extern bool lua_GcCleanListsCheck;
  /// With lua_GcCleanLists: a replay asks ahead for the header of each child it will gray.
  extern bool lua_GcCleanListsPrefetch;
  /// With lua_GcCleanLists: a replay asks ahead for each child's mark bit (prefetches only).
  extern bool lua_GcReplayLookAhead;

  /// Added in our engine implementation (`lua_GcSweepSkipLive`, with lua_GcSideMarks and
  /// lua_GcSweepShadow): the sweep of the main object list never reads a survivor the bitmap marks
  /// (LuaObjectPlusRefs.inl).
  extern bool lua_GcSweepSkipLive;

  /// Added in our engine implementation (`lua_GcLeafSkip`, with lua_GcCleanLists): a replay marks
  /// a clean child table with nothing to traverse without graying or reading it
  /// (LuaGcSideMarks.inl).
  extern bool lua_GcLeafSkip;

  /// Added in our engine implementation (`lua_GcGrayPrefetch`, with lua_GcSideMarks): popping a
  /// table from the gray stack asks for the header of the object below it.
  extern bool lua_GcGrayPrefetch;

  /**
   * Copies the configured convar value into the live runtime flag. Called once during startup, before the front-end UI
   * VM is created, so that `/con lua_IncrementalGC=0` still selects the shipped 5.0 collector for the UI roots.
   */
  void CaptureIncrementalGcStartupSetting() noexcept;
} // namespace moho

namespace moho::lua_incremental
{
  /**
   * Added in our engine implementation: Lua 5.1-style incremental collector
   * state.
   *
   * The object/global layouts are pinned by the x86 binary and by
   * LuaRuntimeTypes.h, so the collector's own state lives here instead of in
   * global_State. The colour bits reuse the unused high bits of GCObject::marked;
   * the shipped 5.0 collector uses 0x01/0x02/0x04/0x10, so the incremental path
   * adds two white bits at 0x08/0x20 and keeps the 5.0 meanings for the rest.
   */
  enum class ELuaVmRole : int
  {
    Baseline = 0,
    FrontendUi,
    SessionUi,
  };

  enum class EState : unsigned char
  {
    Pause,
    Propagate,
    SweepString,
    SweepUserdata,
    SweepThreads,
    SweepObjects,
    Finalize,
  };

  constexpr lu_byte kBlackBit = 0x01;
  constexpr lu_byte kWhite0Bit = 0x08;
  constexpr lu_byte kWhite1Bit = 0x20;
  constexpr lu_byte kWhiteBits = static_cast<lu_byte>(kWhite0Bit | kWhite1Bit);
  constexpr lu_byte kFixedBit = 0x10;
  constexpr lu_byte kFinalizedBit = 0x02;
  constexpr lu_byte kKeyWeakBit = 0x02;
  constexpr lu_byte kValueWeakBit = 0x04;
  constexpr lu_byte kColorMask = static_cast<lu_byte>(kBlackBit | kWhiteBits);

  [[nodiscard]] inline bool IsBlack(
    const GCObject* const object
  ) noexcept
  {
    return (object->gch.marked & kBlackBit) != 0;
  }

  [[nodiscard]] inline bool IsWhite(
    const GCObject* const object
  ) noexcept
  {
    return (object->gch.marked & kWhiteBits) != 0;
  }

  [[nodiscard]] inline bool IsGray(
    const GCObject* const object
  ) noexcept
  {
    return !IsBlack(object) && !IsWhite(object);
  }

  struct SState
  {
    global_State* g = nullptr;
    lua_State* mainThread = nullptr; // identity guard when a global_State is reused
    EState state = EState::Pause;
    lu_byte currentWhite = kWhite0Bit;
    GCObject* gray = nullptr;
    GCObject* grayagain = nullptr;
    GCObject* weak = nullptr;
    int sweepStringBucket = 0;
    GCObject** sweepLink = nullptr;
    lu_mem estimate = 0;
    lu_mem gcdebt = 0;
    int gcPause = 200;
    int gcStepMul = 200;
    bool initialized = false;
    bool running = false;
    bool frameDriven = false;
  };

  [[nodiscard]] SState* Find(global_State* g) noexcept;
  [[nodiscard]] SState& Acquire(global_State* g) noexcept;
  void Release(global_State* g) noexcept;
  [[nodiscard]] bool Active(global_State* g) noexcept;

  /// True only for the two root VMs explicitly registered as UI VMs (front-end UI and world/session UI). The sim,
  /// GameRules, UserPrefs, Colors and transient states are never registered.
  [[nodiscard]] bool UsesIncrementalGc(global_State* g) noexcept;
  void RegisterIncrementalVm(global_State* g) noexcept;
  void UnregisterIncrementalVm(global_State* g) noexcept;

  [[nodiscard]] inline lu_byte White(
    const SState& state
  ) noexcept
  {
    return static_cast<lu_byte>(state.currentWhite & kWhiteBits);
  }

  /// True only for the front-end or world/session UI roots registered at VM construction. `globalUserData` only
  /// identifies the sim VM; it must not be used to infer "UI".
  [[nodiscard]] inline bool IsUiState(
    global_State* const g
  ) noexcept
  {
    return UsesIncrementalGc(g);
  }

  [[nodiscard]] inline bool IsDead(
    const SState& state,
    const GCObject* const object
  ) noexcept
  {
    if ((object->gch.marked & kFixedBit) != 0) {
      return false;
    }
    return (object->gch.marked & static_cast<lu_byte>(state.currentWhite ^ kWhiteBits)) != 0;
  }
} // namespace moho::lua_incremental

// Implemented next to the collector in LuaObject.cpp. C linkage keeps these
// definitions out of the LuaPlus namespace they are written in.
extern "C" {
void scfa_lua51_gc_register_vm(lua_State* L, int role);
void scfa_lua51_gc_step(lua_State* L);
bool scfa_lua51_gc_slice(lua_State* L, int workBudget, bool forceStart);
void scfa_lua51_gc_full(lua_State* L);
void scfa_lua51_gc_link(lua_State* L, GCObject* object, int typeTag);
void scfa_lua51_gc_abandon(global_State* g);
void scfa_lua51_gc_release(global_State* g);
void scfa_lua51_gc_color_userdata(lua_State* L, Udata* userdata);
void scfa_lua51_gc_color_thread(lua_State* L, lua_State* thread);
void scfa_lua51_gc_link_upval(lua_State* L, UpVal* upvalue);
void scfa_lua51_gc_barrier_f(lua_State* L, GCObject* object, GCObject* value);
void scfa_lua51_gc_barrier_back(lua_State* L, Table* table);
void scfa_lua51_gc_barrier_value(lua_State* L, GCObject* object, const LuaPlus::TObject* value);
void scfa_lua51_gc_mark_object(global_State* g, GCObject* object);
void scfa_lua51_gc_revive_string(lua_State* L, GCObject* object);
bool scfa_lua51_gc_sweep_string_active(lua_State* L);
}
