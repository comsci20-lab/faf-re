// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "IClient.h"
using namespace moho;

IClient::IClient(
  const char* name,
  const int index,
  const int32_t ownerId
)
  : mNickname(name)
  , mIndex(index)
  , mOwnerId(ownerId)
{}

/**
 * Returns the client index lane stored in this record.
 */
int IClient::GetIndex() const
{
  return mIndex;
}

/**
 * Returns the owner-id lane stored in this record.
 */
int32_t IClient::GetOwnerId() const
{
  return mOwnerId;
}
