// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CNullClient.h"

#include "scfa/core/utils/Logging.h"

using namespace moho;

/**
 * Runs the null-client derived constructor lane by forwarding to
 * `CClientBase` initialization and binding the `CNullClient` vtable.
 */
CNullClient::CNullClient(
  const int32_t index,
  CClientManagerImpl* manager,
  const char* name,
  const int32_t ownerId,
  BVIntSet& commandSources,
  const uint32_t sourceId
)
  : CClientBase(index, manager, name, ownerId, commandSources, sourceId)
{}

CNullClient::~CNullClient() = default;

float CNullClient::GetStatusMetricA()
{
  return 0.0f;
}

float CNullClient::GetStatusMetricB()
{
  return 0.0f;
}

void CNullClient::Process(
  CMessage& msg
)
{
  (void)msg;
}

void CNullClient::Debug()
{
  scfa::Logf("    CNullClient %p:", static_cast<const void*>(this));
  CClientBase::Debug();
}
