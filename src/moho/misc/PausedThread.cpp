// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/PausedThread.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include "moho/app/WinApp.h"

namespace moho
{
  PausedThread::~PausedThread() = default;
} // namespace moho

/**
 * Captures current thread id, stores Lua state/debug-frame pointers, and allocates one
 * auto-reset resume event.
 */
moho::PausedMainThread::PausedMainThread(
  LuaPlus::LuaState* const luaState,
  lua_Debug* const debugFrame
)
  : mResumeEvent(nullptr)
  , mThreadId(::GetCurrentThreadId())
  , mLuaState(luaState)
  , mDebugFrame(debugFrame)
{
  mResumeEvent = ::CreateEventW(nullptr, FALSE, FALSE, nullptr);
}

/**
 * Closes the resume event lane and tears down the paused-thread object.
 */
moho::PausedMainThread::~PausedMainThread()
{
  (void)::CloseHandle(static_cast<HANDLE>(mResumeEvent));
  mResumeEvent = nullptr;
}

std::uint32_t moho::PausedMainThread::GetThreadId() const
{
  return mThreadId;
}

LuaPlus::LuaState* moho::PausedMainThread::GetLuaState() const
{
  return mLuaState;
}

lua_Debug* moho::PausedMainThread::GetDebugFrame() const
{
  return mDebugFrame;
}

/**
 * Pumps wx pending/idle work until resumed, then self-deletes.
 */
std::uintptr_t moho::PausedMainThread::WaitUntilResumedAndDelete()
{
  bool processIdle = true;
  while (::WaitForSingleObject(static_cast<HANDLE>(mResumeEvent), 0) != WAIT_OBJECT_0) {
    // Added in our engine implementation (plan WPL.4): the window-library pump is the
    // client's (WinApp.h sAppPumpStep).
    if (sAppPumpStep != nullptr && sAppPumpStep(processIdle)) {
      processIdle = true;
      continue;
    }
  }

  const std::uintptr_t deletedAddress = reinterpret_cast<std::uintptr_t>(this);
  delete this;
  return deletedAddress;
}

bool moho::PausedMainThread::Resume()
{
  return ::SetEvent(static_cast<HANDLE>(mResumeEvent)) != FALSE;
}

/**
 * Stores paused thread id and Lua state/debug-frame pointers and allocates one auto-reset
 * resume event.
 */
moho::PausedChildThread::PausedChildThread(
  const std::uint32_t pausedThreadId,
  LuaPlus::LuaState* const luaState,
  lua_Debug* const debugFrame
)
  : mResumeEvent(nullptr)
  , mThreadId(pausedThreadId)
  , mLuaState(luaState)
  , mDebugFrame(debugFrame)
{
  mResumeEvent = ::CreateEventW(nullptr, FALSE, FALSE, nullptr);
}

/**
 * Closes the resume event lane and tears down the paused-thread object.
 */
moho::PausedChildThread::~PausedChildThread()
{
  (void)::CloseHandle(static_cast<HANDLE>(mResumeEvent));
  mResumeEvent = nullptr;
}

std::uint32_t moho::PausedChildThread::GetThreadId() const
{
  return mThreadId;
}

LuaPlus::LuaState* moho::PausedChildThread::GetLuaState() const
{
  return mLuaState;
}

lua_Debug* moho::PausedChildThread::GetDebugFrame() const
{
  return mDebugFrame;
}

/**
 * Blocks until resumed, then self-deletes.
 */
std::uintptr_t moho::PausedChildThread::WaitUntilResumedAndDelete()
{
  (void)::WaitForSingleObject(static_cast<HANDLE>(mResumeEvent), INFINITE);
  const std::uintptr_t deletedAddress = reinterpret_cast<std::uintptr_t>(this);
  delete this;
  return deletedAddress;
}

bool moho::PausedChildThread::Resume()
{
  return ::SetEvent(static_cast<HANDLE>(mResumeEvent)) != FALSE;
}
