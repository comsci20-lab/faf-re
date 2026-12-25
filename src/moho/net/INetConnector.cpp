// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "INetConnector.h"

using namespace moho;

/**
 * Base constructor lane that installs the INetConnector vtable.
 */
INetConnector::INetConnector() = default;

/**
 * Deleting-destructor thunk for the interface base.
 */
INetConnector::~INetConnector() = default;

/**
 * Default no-op debug hook for connectors that do not override it.
 */
void INetConnector::Debug() {}
