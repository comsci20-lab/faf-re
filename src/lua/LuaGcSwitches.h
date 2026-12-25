// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the switches of the shipped collector's mark and sweep.
namespace moho
{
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
} // namespace moho
