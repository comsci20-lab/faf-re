// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "INetConnection.h"

#include "CMessage.h"

using namespace moho;

/**
 * Stores a caller-provided byte span [start, end).
 */
NetDataSpan::NetDataSpan(
  uint8_t* const begin,
  uint8_t* const finish
) noexcept
  : start(begin)
  , end(finish)
{}

/**
 * Creates a span over a message's whole wire buffer [mBuff.start_, mBuff.end_):
 * the 3-byte type/size header followed by the payload.
 */
NetDataSpan::NetDataSpan(
  const CMessage& message
) noexcept
  : start(reinterpret_cast<std::uint8_t*>(message.mBuff.start_))
  , end(reinterpret_cast<std::uint8_t*>(message.mBuff.end_))
{}

/**
 * Returns byte length of [start, end).
 */
size_t NetDataSpan::size() const noexcept
{
  return static_cast<size_t>(end - start);
}

/**
 * Returns span start pointer.
 */
uint8_t* NetDataSpan::data() const noexcept
{
  return start;
}

/**
 * Queues one whole message on the connection.
 */
void INetConnection::Write(
  const CMessage& message
)
{
  NetDataSpan span(message);
  Write(&span);
}
