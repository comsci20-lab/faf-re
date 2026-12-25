// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "SNetPacket.h"

#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Logging.h"
#include "platform/Platform.h"
#include <utility>
using namespace moho;

/**
 * Formats packet state as `l=<size> <type>`, appends sequence header fields for
 * non-NAT frames, and dumps first bytes for NAT-traversal packets.
 */
fa::string SNetPacket::ToString() const
{
  fa::string packetState;
  NetPacketTypeToStr(header.mType, packetState);

  // Prefix: "l=<size> <state>"
  auto out = scfa::STR_Printf("l=%d %s", mSize, packetState.c_str());

  // For states 0..7: print header fields
  if (header.mType < PT_NATTraversal) {
    out.append(
      scfa::STR_Printf(
        " mask=%x ser=%d irt=%d seq=%d required=%d",
        static_cast<unsigned>(header.mEarlyMask),
        static_cast<int>(header.mSerialNumber),
        static_cast<int>(header.mInResponseTo),
        static_cast<int>(header.mSequenceNumber),
        static_cast<int>(header.mExpectedSequenceNumber)
      )
        .c_str()
    );
  }
  // For type == 8: hex dump first up to 20 bytes starting at mType
  else if (header.mType == PT_NATTraversal) {
    const auto base = reinterpret_cast<const unsigned char*>(&header.mType);
    unsigned max = static_cast<unsigned>(mSize);
    if (max > 20) {
      max = 20;
    }
    for (unsigned i = 0; i < max; ++i) {
      out.append(scfa::STR_Printf(" %02x", static_cast<unsigned>(base[i])).c_str());
    }
    if (static_cast<unsigned>(mSize) > 0x14u) {
      out.append(" ...");
    }
  }

  // For state >=9 and !=8: only the prefix is shown
  return out;
}

/**
 * Logs packet age, size, resend count, type and sequence/payload header fields.
 */
void SNetPacket::LogPacket(
  const char* dirType,
  const int64_t receiveOrSentTime
) const
{
  scfa::Logf("      %s %7dusec old:", dirType, static_cast<int64_t>(receiveOrSentTime - mSentTime));
  scfa::Logf("        sizeof=%d bytes", mSize);
  scfa::Logf("        resend total=%d", mResendCount);

  fa::string buf;
  if (header.mType >= PT_NumTypes) {
    buf = scfa::STR_Printf("?[%d)", std::to_underlying(header.mType));
  } else {
    NetPacketTypeToStr(header.mType, buf);
  }

  scfa::Logf("        type=%s", buf.c_str());
  scfa::Logf("        ahead mask=%08x", header.mEarlyMask);
  scfa::Logf("        packet serial=%d", header.mSerialNumber);
  scfa::Logf("        in reply to id=%d", header.mInResponseTo);
  scfa::Logf("        packet sequence=%d", header.mSequenceNumber);
  scfa::Logf("        required sequence number=%d", header.mExpectedSequenceNumber);
  scfa::Logf("        content length=%d", header.mPayloadLength);
}
