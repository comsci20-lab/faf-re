// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CNetNullConnector.h"

using namespace moho;

/**
 * Constructor lane that installs the CNetNullConnector vtable.
 */
CNetNullConnector::CNetNullConnector() = default;

/**
 * Runs deleting-destructor behavior and restores base connector vtable.
 */
CNetNullConnector::~CNetNullConnector() = default;

/**
 * Deletes this connector instance.
 */
void CNetNullConnector::Destroy()
{
  delete this;
}

/**
 * Returns `ENetProtocolType::kNone`.
 */
ENetProtocolType CNetNullConnector::GetProtocol()
{
  return ENetProtocolType::kNone;
}

/**
 * Returns local port `0`.
 */
u_short CNetNullConnector::GetLocalPort()
{
  return 0;
}

/**
 * No-op connect path; always returns null.
 */
INetConnection* CNetNullConnector::Connect(
  const u_long address,
  const u_short port
)
{
  (void)address;
  (void)port;
  return nullptr;
}

/**
 * Null connector has no pending peers; always returns false.
 */
bool CNetNullConnector::FindNextAddress(
  u_long& outAddress,
  u_short& outPort
)
{
  (void)outAddress;
  (void)outPort;
  return false;
}

/**
 * No-op accept path; always returns null.
 */
INetConnection* CNetNullConnector::Accept(
  const u_long address,
  const u_short port
)
{
  (void)address;
  (void)port;
  return nullptr;
}

/**
 * No-op reject path.
 */
void CNetNullConnector::Reject(
  const u_long address,
  const u_short port
)
{
  (void)address;
  (void)port;
}

void CNetNullConnector::Pull() {}

void CNetNullConnector::Push() {}

void CNetNullConnector::SelectEvent(
  HANDLE ev
)
{
  (void)ev;
}

/**
 * Returns an empty send-stamp snapshot (`items` empty, duration/end = 0).
 */
SSendStampWindow CNetNullConnector::SnapshotSendStamps(
  const int32_t since
)
{
  (void)since;
  return {0u, 0u};
}
