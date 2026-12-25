// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CLocalClient.h"

#include <mutex>

#include "CClientManagerImpl.h"
#include "CMessage.h"
#include "scfa/core/utils/Logging.h"
using namespace moho;

/**
 * Runs the local-client derived constructor lane by forwarding to
 * `CClientBase` initialization and binding the `CLocalClient` vtable.
 */
CLocalClient::CLocalClient(
  int32_t index,
  CClientManagerImpl* manager,
  const char* name,
  const int32_t ownerId,
  BVIntSet& commandSources,
  uint32_t sourceId
)
  : CClientBase(index, manager, name, ownerId, commandSources, sourceId)
{}

/**
 * float ()
 *
 * Returns constant `0.0f` for local clients.
 */
float CLocalClient::GetStatusMetricA()
{
  return 0.0f;
}

/**
 * float ()
 *
 * Returns constant `0.0f` for local clients.
 */
float CLocalClient::GetStatusMetricB()
{
  return 0.0f;
}

/**
 * Takes manager lock, runs shared base incoming-message processing, and
 * signals the manager's current event unless the manager is inside `DoBeat`.
 */
void CLocalClient::Process(
  CMessage& msg
)
{
  std::scoped_lock lock(mManager->mLock);
  CClientBase::Process(msg);
  if (mManager->mCurrentEvent != nullptr && !mManager->mInDoBeat) {
    SetEvent(mManager->mCurrentEvent);
  }
}

/**
 * void ()
 *
 * Logs local client banner then forwards to `CClientBase::Debug()`.
 */
void CLocalClient::Debug()
{
  scfa::Logf("    CLocalClient %p:", static_cast<const void*>(this));
  CClientBase::Debug();
}
