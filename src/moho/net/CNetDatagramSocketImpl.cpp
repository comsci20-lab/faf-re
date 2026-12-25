// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CNetDatagramSocketImpl.h"
#include <algorithm>
#include <cstring>
#include <exception>

#include "CMessage.h"
#include "Common.h"
#include "scfa/core/utils/Logging.h"
#include "INetDatagramHandler.h"
using namespace moho;

/**
 * Releases datagram socket handle and optional WSA event.
 */
CNetDatagramSocketImpl::~CNetDatagramSocketImpl()
{
  platform::net::CloseSocket(mSocket);
  if (mEvent != nullptr) {
    platform::net::CloseSocketEvent(mEvent);
  }
}

/**
 * Broadcast helper that forwards to `Send(..., -1, port)`.
 */
void CNetDatagramSocketImpl::SendDefault(
  CMessage* msg,
  const u_short port
)
{
  Send(msg, static_cast<u_long>(-1), port);
}

/**
 * Sends one UDP datagram and logs truncation/errors.
 */
void CNetDatagramSocketImpl::Send(
  CMessage* msg,
  const u_long address,
  const u_short port
)
{
  sockaddr_in to{};
  to.sin_family = AF_INET;
  to.sin_port = htons(port);
  to.sin_addr.s_addr = htonl(address);

  const char* const payloadStart = msg->mBuff.start_;
  const int payloadSize = static_cast<int>(msg->mBuff.end_ - payloadStart);

  const int sent = platform::net::SendTo(mSocket, payloadStart, payloadSize, to);
  if (sent >= 0) {
    if (sent < payloadSize) {
      scfa::Logf("CNetDatagramSocketImpl::Send: msg cut short, only %d of %d bytes sent.", sent, payloadSize);
    }
  } else {
    scfa::Logf("CNetDatagramSocketImpl::Send: send() errors: %s", NET_GetWinsockErrorString());
  }
}

/**
 * Drains datagrams in non-blocking mode and dispatches each payload to the
 * bound datagram handler.
 */
void CNetDatagramSocketImpl::Pull()
{
  if (mEvent != nullptr) {
    platform::net::ResetSocketEvent(mEvent);
  }

  static constexpr int kRecvCapacity = static_cast<int>(kNetIoBufferSize);
  char recvBuffer[kNetIoBufferSize];

  sockaddr_in from{};
  int bytesRead = platform::net::RecvFrom(mSocket, recvBuffer, kRecvCapacity, &from);

  // The socket is open to anyone on the network. Handling a datagram runs
  // script, so stop after a batch rather than chase a flood: the rest stays
  // queued, and the next `recvfrom` re-arms the read event for it.
  constexpr int kMaxDatagramsPerPull = 64;
  int datagramsHandled = 0;

  if (bytesRead >= 0) {
    CMessage msg{};
    do {
      msg.mBuff.Resize(bytesRead, 0);
      // Raw datagram receive blob into the message buffer.
      std::copy_n(recvBuffer, static_cast<size_t>(bytesRead), msg.mBuff.start_);

      const u_short peerPort = ntohs(from.sin_port);
      const u_long peerAddress = ntohl(from.sin_addr.s_addr);

      // A sender always transmits one whole message, so its header's
      // wire-size is the datagram length. Handlers read the payload by that
      // header size: anything else would read past the datagram.
      if (bytesRead >= 3 && msg.GetSize() == static_cast<unsigned>(bytesRead)) {
        try {
          mDatagramHandler->OnDatagram(&msg, this, peerAddress, peerPort);
        } catch (const std::exception& e) {
          // A short payload ends in `BinaryReader::PrematureEOF`; unhandled,
          // it would abort the task thread that owns this socket.
          static int sMalformedLogged = 0;
          if (sMalformedLogged < 16) {
            ++sMalformedLogged;
            scfa::Logf(
              "CNetDatagramSocketImpl::Pull: dropping malformed datagram from %s:%d: %s",
              NET_GetDottedOctetFromUInt32(peerAddress).c_str(),
              static_cast<int>(peerPort),
              e.what()
            );
          }
        }
      }

      msg.Clear();

      if (++datagramsHandled >= kMaxDatagramsPerPull) {
        return;
      }

      std::memset(&from, 0, sizeof(from));
      bytesRead = platform::net::RecvFrom(mSocket, recvBuffer, kRecvCapacity, &from);
    } while (bytesRead >= 0);
  }

  if (platform::net::LastError() != platform::net::error::kWouldBlock) {
    scfa::Logf("CNetBroadcastSocketImpl::Pull: recv() errors: %s", NET_GetWinsockErrorString());
  }
}

/**
 * Lazily allocates WSA event and subscribes socket to `FD_READ`.
 */
HANDLE CNetDatagramSocketImpl::CreateEvent()
{
  if (mEvent == nullptr) {
    const HANDLE h = platform::net::CreateSocketEvent();
    mEvent = h;
    platform::net::SelectSocketEvents(mSocket, h, platform::net::kEventRead);
  }
  return mEvent;
}

/**
 * Initializes datagram socket object fields; this same field-init lane is also
 * emitted inline inside `NET_OpenDatagramSocket`.
 */
CNetDatagramSocketImpl::CNetDatagramSocketImpl(
  INetDatagramHandler* handler,
  const platform::net::Socket sock
)
  : mDatagramHandler(handler)
  , mSocket(sock)
  , mEvent(nullptr)
{}
