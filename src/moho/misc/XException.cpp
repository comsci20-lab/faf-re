// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "XException.h"

#include <cstdint>

#include "legacy/containers/String.h"

namespace moho
{
  std::uint32_t PLAT_GetCallStack(void* contextRecord, std::uint32_t maxFrames, std::uintptr_t* outFrames);
  fa::string PLAT_FormatCallstack(std::int32_t firstFrame, std::int32_t endFrame, const std::uintptr_t* frames);
} // namespace moho

using namespace moho;

XException::XException(
  const char* const message,
  const bool captureCallstack
)
  : std::runtime_error(message)
  , mCallstack{}
  , mTopStack(0)
  , mMsg()
{
  if (captureCallstack) {
    mTopStack = moho::PLAT_GetCallStack(nullptr, static_cast<std::uint32_t>(mCallstack.size()), mCallstack.data());
  }
}

/**
 * Builds runtime_error payload and captures current callstack snapshot.
 */
XException::XException(
  const char* const message
)
  : XException(message, true)
{}

/**
 * Copies runtime_error payload plus callstack/message lanes.
 */
XException::XException(
  const XException& other
)
  : std::runtime_error(other)
  , mCallstack(other.mCallstack)
  , mTopStack(other.mTopStack)
  , mMsg(other.mMsg)
{}

/**
 * Releases cached formatted message payload and tears down runtime_error state.
 */
XException::~XException() noexcept = default;

/**
 * Lazily builds and returns cached error text, appending original callstack text when available.
 */
const char* XException::what() const noexcept
{
  if (mMsg.empty()) {
    mMsg = std::runtime_error::what();
    if (mTopStack != 0) {
      mMsg.append("\n\nOriginal backtrace:\n\n");
      const fa::string formatted =
        moho::PLAT_FormatCallstack(0, static_cast<std::int32_t>(mTopStack), mCallstack.data());
      mMsg.append(formatted.c_str());
    }
  }

  return mMsg.c_str();
}
